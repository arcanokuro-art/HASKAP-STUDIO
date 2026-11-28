#include "SessionView.h"

#include "PatternEditor.h"
#include "ArrangementPreview.h"
#include "composition/Midi.h"

#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressBar>
#include <QSaveFile>
#include <QSpinBox>
#include <QStatusBar>
#include <QTimer>
#include <QToolBar>
#include <QVBoxLayout>

#include <algorithm>
#include <stdexcept>

namespace {
constexpr auto projectFilter = QT_TRANSLATE_NOOP("SessionView", "Proyecto Haskap (*.haskap)");
constexpr auto waveFilter = QT_TRANSLATE_NOOP("SessionView", "Audio WAV (*.wav)");
constexpr auto midiFilter = QT_TRANSLATE_NOOP("SessionView", "Archivo MIDI (*.mid *.midi)");

QByteArray readFile(const QString &path, qint64 limit)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > limit)
        throw std::runtime_error("file");
    return file.readAll();
}

std::span<const std::uint8_t> bytes(const QByteArray &data)
{
    return {reinterpret_cast<const std::uint8_t *>(data.constData()), std::size_t(data.size())};
}

QSpinBox *spin(int minimum, int maximum, int initial)
{
    auto *field = new QSpinBox;
    field->setRange(minimum, maximum);
    field->setValue(initial);
    field->setKeyboardTracking(false);
    return field;
}
}

SessionView::SessionView(QMainWindow &window, QMenu &fileMenu, QMenu &settingsMenu, QAction &quit)
    : QObject(&window), window_(window)
{
    window_.setDockNestingEnabled(true);
    transport_ = new QToolBar(&window_);
    transport_->setObjectName(QStringLiteral("transport"));
    window_.addToolBar(transport_);
    play_ = transport_->addAction(QString{});
    stop_ = transport_->addAction(QString{});
    tone_ = transport_->addAction(QString{});
    source_ = new QComboBox;
    device_ = new QComboBox;
    tempo_ = spin(30, 300, project_.bpm);
    beats_ = spin(1, 16, project_.beats);
    denominator_ = new QComboBox;
    denominator_->addItems({QStringLiteral("2"), QStringLiteral("4"), QStringLiteral("8"), QStringLiteral("16")});
    denominator_->setCurrentIndex(1);
    for (QWidget *widget : std::initializer_list<QWidget *>{source_, device_, tempo_, beats_, denominator_})
        transport_->addWidget(widget);
    const auto addMenu = [this, &settingsMenu](QMenu *menu) {
        window_.menuBar()->insertMenu(settingsMenu.menuAction(), menu);
        return menu;
    };
    editMenu_ = addMenu(new QMenu(&window_));
    undo_ = editMenu_->addAction(QString{});
    redo_ = editMenu_->addAction(QString{});
    undo_->setShortcut(QKeySequence::Undo);
    redo_->setShortcut(QKeySequence::Redo);
    viewMenu_ = addMenu(new QMenu(&window_));
    insertMenu_ = addMenu(new QMenu(&window_));
    tracksMenu_ = addMenu(new QMenu(&window_));
    waveAction_ = insertMenu_->addAction(QString{});
    midiIn_ = insertMenu_->addAction(QString{});
    open_ = new QAction(&window_);
    save_ = new QAction(&window_);
    midiOut_ = new QAction(&window_);
    for (auto *action : {open_, save_, midiOut_})
        fileMenu.insertAction(&quit, action);
    fileMenu.insertSeparator(&quit);
    open_->setShortcut(QKeySequence::Open);
    save_->setShortcut(QKeySequence::Save);
    scan_ = settingsMenu.addAction(QString{});
    midiInputs_ = settingsMenu.addMenu(QString{});
    connect(midiInputs_, &QMenu::aboutToShow, this, &SessionView::refreshMidiInputs);
    const auto dock = [this](const char *id, Qt::DockWidgetArea area, QWidget *content) {
        auto *panel = new QDockWidget(&window_);
        panel->setObjectName(QLatin1StringView(id));
        panel->setWidget(content);
        window_.addDockWidget(area, panel);
        viewMenu_->addAction(panel->toggleViewAction());
        return panel;
    };
    auto *pianoHost = new QWidget;
    editor_ = new PatternEditor(project_.patterns, pianoHost);
    rack_ = dock("rack", Qt::TopDockWidgetArea, editor_);
    piano_ = dock("piano", Qt::TopDockWidgetArea, pianoHost);
    window_.splitDockWidget(rack_, piano_, Qt::Horizontal);
    library_ = new QListWidget;
    libraryDock_ = dock("library", Qt::RightDockWidgetArea, library_);
    tracks_ = new QListWidget;
    tracksDock_ = dock("tracks", Qt::LeftDockWidgetArea, tracks_);
    tracksMenu_->addAction(tracksDock_->toggleViewAction());
    auto *mixerHost = new QWidget;
    auto *mixerLayout = new QVBoxLayout(mixerHost);
    gain_ = spin(0, 100, project_.gain);
    peak_ = new QProgressBar;
    peak_->setRange(0, 1000);
    mixerLayout->addWidget(gain_);
    mixerLayout->addWidget(peak_);
    mixer_ = dock("mixer", Qt::BottomDockWidgetArea, mixerHost);
    arrangement_ = new QLabel;
    arrangement_->setMargin(16);
    arrangement_->setWordWrap(true);
    auto *arrangementHost = new QWidget(&window_);
    auto *arrangementLayout = new QVBoxLayout(arrangementHost);
    arrangementLayout->addWidget(arrangement_);
    preview_ = new ArrangementPreview;
    arrangementLayout->addWidget(preview_, 1);
    window_.setCentralWidget(arrangementHost);
    meterInfo_ = new QLabel(&window_);
    window_.statusBar()->addPermanentWidget(meterInfo_);

    connect(undo_, &QAction::triggered, editor_, &PatternEditor::undo);
    connect(redo_, &QAction::triggered, editor_, &PatternEditor::redo);
    connect(editor_, &PatternEditor::edited, this, &SessionView::refreshTracks);
    connect(editor_, &PatternEditor::selectionChanged, this, &SessionView::refreshTracks);
    connect(source_, &QComboBox::currentIndexChanged, this, &SessionView::refreshTracks);
    connect(play_, &QAction::triggered, this, [this] { play(); });
    connect(tone_, &QAction::triggered, this, [this] { play(true); });
    connect(stop_, &QAction::triggered, this, [this] { output_.stop(); refreshMeter(); });
    connect(waveAction_, &QAction::triggered, this, &SessionView::loadWave);
    connect(scan_, &QAction::triggered, this, &SessionView::refreshDevices);
    connect(open_, &QAction::triggered, this, [this] { fileProject(false); });
    connect(save_, &QAction::triggered, this, [this] { fileProject(true); });
    connect(midiIn_, &QAction::triggered, this, [this] { midi(false); });
    connect(midiOut_, &QAction::triggered, this, [this] { midi(true); });
    connect(library_, &QListWidget::itemActivated, this, [this] { source_->setCurrentIndex(1); });
    connect(device_, &QComboBox::currentIndexChanged, this, [this] { output_.stop(); refreshMeter(); });
    connect(tempo_, &QSpinBox::valueChanged, this, [this](int value) { project_.bpm = value; });
    connect(beats_, &QSpinBox::valueChanged, this, [this](int value) { project_.beats = value; });
    connect(denominator_, &QComboBox::currentIndexChanged, this, [this](int index) { project_.denominator = 2 << index; });
    connect(gain_, &QSpinBox::valueChanged, this, [this](int value) {
        project_.gain = value;
        output_.setGain(value / 100.0f);
    });
    auto *meter = new QTimer(this);
    connect(meter, &QTimer::timeout, this, &SessionView::refreshMeter);
    connect(meter, &QTimer::timeout, this, [this] {
        for (int index = 0; index < 32; ++index) {
            const auto key = midiInput_.nextKey();
            if (!key)
                break;
            editor_->enterMidiNote(key->pitch, key->velocity);
        }
    });
    meter->start(30);
    retranslate();
    refreshDevices();
}

void SessionView::retranslate()
{
    transport_->setWindowTitle(tr("Transporte"));
    play_->setText(tr("Reproducir"));
    play_->setToolTip(tr("El patrón se actualiza al volver a reproducir"));
    stop_->setText(tr("Detener"));
    tone_->setText(tr("Tono de prueba"));
    editMenu_->setTitle(tr("&Editar"));
    undo_->setText(tr("Deshacer"));
    redo_->setText(tr("Rehacer"));
    viewMenu_->setTitle(tr("&Ver"));
    tracksMenu_->setTitle(tr("&Pistas"));
    insertMenu_->setTitle(tr("&Insertar"));
    waveAction_->setText(tr("Importar WAV…"));
    midiIn_->setText(tr("Importar MIDI al canal…"));
    midiOut_->setText(tr("Exportar MIDI del canal…"));
    open_->setText(tr("Abrir proyecto…"));
    save_->setText(tr("Guardar proyecto como…"));
    scan_->setText(tr("Listar salidas de audio"));
    midiInputs_->setTitle(tr("Entrada MIDI por pasos"));
    rack_->setWindowTitle(tr("Channel Rack"));
    piano_->setWindowTitle(tr("Piano Roll"));
    libraryDock_->setWindowTitle(tr("Biblioteca"));
    tracksDock_->setWindowTitle(tr("Control de pistas"));
    mixer_->setWindowTitle(tr("Mezclador"));

    tempo_->setSuffix(tr(" BPM"));
    beats_->setPrefix(tr("Compás "));
    denominator_->setAccessibleName(tr("Denominador del compás"));
    gain_->setPrefix(tr("Maestro "));
    gain_->setSuffix(QStringLiteral(" %"));
    peak_->setFormat(tr("Pico %v / 1000"));
    if (device_->count() == 1 && devices_.empty())
        device_->setItemText(0, tr("Sin salida de audio"));
    const int selection = std::max(source_->currentIndex(), 0);
    source_->clear();
    source_->addItems({tr("Patrón"), tr("Audio importado")});
    source_->setCurrentIndex(selection);
    editor_->retranslate();
    refreshLibrary();
    refreshTracks();
    refreshMeter();
}

void SessionView::message(const QString &text)
{
    QMessageBox::warning(&window_, window_.windowTitle(), text);
}

QString SessionView::selectFile(const QString &caption, const QString &filter, bool save) const
{
    QFileDialog dialog(&window_, caption, {}, filter);
    dialog.setOption(QFileDialog::DontUseNativeDialog);
    dialog.setAcceptMode(save ? QFileDialog::AcceptSave : QFileDialog::AcceptOpen);
    dialog.setFileMode(save ? QFileDialog::AnyFile : QFileDialog::ExistingFile);
    if (save)
        dialog.setDefaultSuffix(filter == tr(projectFilter) ? QStringLiteral("haskap") : QStringLiteral("mid"));
    return dialog.exec() == QDialog::Accepted ? dialog.selectedFiles().value(0) : QString{};
}

void SessionView::refreshDevices()
{
    const int previous = device_->currentIndex() >= 0 ? device_->currentData().toInt() : output_.defaultDevice();
    device_->clear();
    devices_ = output_.devices();
    for (const auto &item : devices_)
        device_->addItem(QString::fromLocal8Bit(item.name.data(), qsizetype(item.name.size())), item.id);
    if (devices_.empty())
        device_->addItem(tr("Sin salida de audio"), -1);
    const auto selected = device_->findData(previous);
    device_->setCurrentIndex(std::max(0, selected));
}

void SessionView::play(bool testTone)
{
    const int choice = device_->currentIndex();
    if (choice < 0 || choice >= int(devices_.size())) {
        message(tr("No se encontró una salida de audio estéreo."));
        return;
    }
    const auto &device = devices_.at(choice);
    const bool pattern = !testTone && source_->currentIndex() == 0;
    if (!pattern && !testTone && wave_.frames.empty()) {
        message(tr("Importa un archivo WAV antes de reproducir audio."));
        return;
    }
    try {
        auto audio = testTone ? haskap::tone(device.rate)
            : pattern ? haskap::renderPattern(project_.patterns.at(editor_->currentPattern()), project_.bpm, device.rate,
                                          project_.beats, project_.denominator)
            : haskap::resample(wave_, device.rate);
        if (!output_.play(device.id, std::move(audio), pattern))
            message(tr("No se pudo abrir la salida de audio seleccionada."));
    } catch (const std::exception &) {
        message(tr("No se pudo preparar el audio."));
    }
}

void SessionView::loadWave()
{
    const auto path = selectFile(tr("Importar audio"), tr(waveFilter), false);
    if (path.isEmpty())
        return;
    try {
        auto audio = haskap::decodeWave(bytes(readFile(path, 192 * 1024 * 1024)));
        output_.stop();
        wave_ = std::move(audio);
        project_.wave = path;
        source_->setCurrentIndex(1);
        refreshLibrary();
        refreshTracks();
    } catch (const std::exception &) {
        message(tr("No se pudo importar el WAV. Usa audio mono o estéreo en PCM o IEEE float de 32 bits."));
    }
}

void SessionView::fileProject(bool save)
{
    const auto path = selectFile(save ? tr("Guardar proyecto") : tr("Abrir proyecto"), tr(projectFilter), save);
    if (path.isEmpty())
        return;
    try {
        if (save) {
            saveProject(path, project_);
            return;
        }
        auto project = openProject(path);
        haskap::Audio audio;
        if (!project.wave.isEmpty())
            audio = haskap::decodeWave(bytes(readFile(project.wave, 192 * 1024 * 1024)));
        output_.stop();
        project_ = std::move(project);
        wave_ = std::move(audio);
        refreshProject();
    } catch (const std::exception &) {
        message(save ? tr("No se pudo guardar el proyecto.")
                     : tr("No se pudo abrir el proyecto o falta el WAV referenciado."));
    }
}

void SessionView::midi(bool save)
{
    const auto path = selectFile(save ? tr("Exportar MIDI") : tr("Importar MIDI"), tr(midiFilter), save);
    if (path.isEmpty())
        return;
    try {
        if (!save) {
            editor_->replaceChannelNotes(haskap::importMidi(bytes(readFile(path, 2 * 1024 * 1024))));
            source_->setCurrentIndex(0);
            return;
        }
        const auto &notes = project_.patterns.at(editor_->currentPattern()).channels.at(editor_->currentChannel()).notes;
        const auto data = haskap::exportMidi(notes, project_.bpm);
        QSaveFile file(path);
        if (!file.open(QIODevice::WriteOnly)
            || file.write(reinterpret_cast<const char *>(data.data()), qsizetype(data.size())) != qsizetype(data.size())
            || !file.commit())
            throw std::runtime_error("MIDI write");
    } catch (const std::exception &) {
        message(save ? tr("No se pudo exportar el MIDI.")
                     : tr("No se pudo importar el MIDI. Se admite un patrón de hasta cuatro pulsos."));
    }
}

void SessionView::refreshProject()
{
    tempo_->setValue(project_.bpm);
    beats_->setValue(project_.beats);
    denominator_->setCurrentText(QString::number(project_.denominator));
    gain_->setValue(project_.gain);
    editor_->reset();
    source_->setCurrentIndex(wave_.frames.empty() ? 0 : 1);
    refreshLibrary();
    refreshTracks();
}

void SessionView::refreshLibrary()
{
    library_->clear();
    if (!project_.wave.isEmpty())
        library_->addItem(QFileInfo(project_.wave).fileName());
}

void SessionView::refreshTracks()
{
    tracks_->clear();
    if (source_->currentIndex() == 1) {
        preview_->showAudio(wave_);
        const auto name = QFileInfo(project_.wave).fileName();
        if (!name.isEmpty())
            tracks_->addItem(name);
        arrangement_->setText(name.isEmpty() ? tr("Arreglo · Sin audio importado")
            : tr("Arreglo · Audio importado: %1").arg(name));
        return;
    }
    const auto index = editor_->currentPattern();
    const auto &pattern = project_.patterns.at(index);
    preview_->showPattern(pattern);
    const auto &channels = pattern.channels;
    for (std::size_t channel = 0; channel < channels.size(); ++channel) {
        const auto &entry = channels[channel];
        const auto name = entry.name.empty() ? tr("Canal %1").arg(channel + 1) : QString::fromStdString(entry.name);
        tracks_->addItem(entry.mute ? tr("%1 · Silenciado").arg(name) : name);
    }
    arrangement_->setText(tr("Arreglo · Patrón %1 en bucle").arg(index + 1));
}

void SessionView::refreshMeter()
{
    const bool active = output_.active();
    peak_->setValue(active ? int(output_.peak() * 1000) : 0);
    preview_->setPosition(output_.position());
    const auto index = device_->currentIndex();
    const auto rate = index >= 0 && index < int(devices_.size()) ? devices_[index].rate : 0;
    meterInfo_->setText(tr("%1 Hz · Bloques perdidos: %2 · %3")
        .arg(rate).arg(output_.xruns()).arg(active ? tr("Reproduciendo") : tr("Detenido")));
}

void SessionView::refreshMidiInputs()
{
    midiInputs_->clear();
    auto *off = midiInputs_->addAction(tr("Desconectar entrada MIDI"));
    off->setEnabled(midiPort_ >= 0);
    connect(off, &QAction::triggered, this, [this] {
        midiInput_.close();
        midiPort_ = -1;
    });
    const auto ports = midiInput_.ports();
    if (ports.empty()) {
        midiInputs_->addAction(tr("Sin entradas MIDI disponibles"))->setEnabled(false);
        return;
    }
    for (unsigned index = 0; index < ports.size(); ++index) {
        const auto &name = ports[index];
        auto *action = midiInputs_->addAction(QString::fromUtf8(name.data(), qsizetype(name.size())));
        action->setCheckable(true);
        action->setChecked(int(index) == midiPort_);
        connect(action, &QAction::triggered, this, [this, index] {
            midiPort_ = midiInput_.open(index) ? int(index) : -1;
            if (midiPort_ < 0)
                message(tr("No se pudo abrir la entrada MIDI."));
        });
    }
}
