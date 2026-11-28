#include "PatternEditor.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPushButton>
#include <QShortcut>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <array>
#include <functional>

namespace {
class PianoGrid final : public QTableWidget {
public:
    using QTableWidget::QTableWidget;
    std::function<void(int, int)> brush;

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        last_ = {};
        QTableWidget::mousePressEvent(event);
    }

    void mouseMoveEvent(QMouseEvent *event) override
    {
        const auto index = indexAt(event->position().toPoint());
        if (brush && (event->buttons() & Qt::LeftButton) && index.isValid() && index != last_) {
            last_ = index;
            brush(index.row(), index.column());
        }
        QTableWidget::mouseMoveEvent(event);
    }

private:
    QModelIndex last_;
};

QSpinBox *number(int minimum, int maximum, int value = 0)
{
    auto *field = new QSpinBox;
    field->setRange(minimum, maximum);
    field->setValue(value);
    return field;
}

QPushButton *button(QBoxLayout *layout, const char *id)
{
    auto *control = new QPushButton;
    control->setObjectName(QLatin1StringView(id));
    layout->addWidget(control);
    return control;
}
}

PatternEditor::PatternEditor(std::vector<haskap::Pattern> &patterns, QWidget *pianoHost, QWidget *parent)
    : QWidget(parent), patterns_(patterns)
{
    auto *rack = new QVBoxLayout(this);
    auto *controls = new QHBoxLayout;
    rack->addLayout(controls);
    patternsBox_ = new QComboBox;
    controls->addWidget(patternsBox_);
    auto *addPattern = button(controls, "addPattern");
    auto *duplicatePattern = button(controls, "duplicatePattern");
    auto *removePattern = button(controls, "removePattern");
    connect(addPattern, &QPushButton::clicked, this, [this] {
        if (patterns_.size() < 64) {
            remember();
            patterns_.emplace_back();
            refresh();
            patternsBox_->setCurrentIndex(int(patterns_.size()) - 1);
            emit edited();
        }
    });
    connect(duplicatePattern, &QPushButton::clicked, this, [this] {
        if (patterns_.size() < 64) {
            remember();
            patterns_.push_back(pattern());
            refresh();
            patternsBox_->setCurrentIndex(int(patterns_.size()) - 1);
            emit edited();
        }
    });
    connect(removePattern, &QPushButton::clicked, this, [this] {
        if (patterns_.size() > 1) {
            remember();
            patterns_.erase(patterns_.begin() + currentPattern());
            refresh();
            emit edited();
        }
    });
    swing_ = number(0, 100);
    controls->addWidget(swing_);

    steps_ = new QTableWidget(0, haskap::stepsPerBar);
    steps_->setObjectName(QStringLiteral("stepGrid"));
    steps_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    steps_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    steps_->verticalHeader()->setSectionsClickable(true);
    rack->addWidget(steps_);
    connect(steps_->verticalHeader(), &QHeaderView::sectionClicked, this, [this](int row) {
        steps_->setCurrentCell(row, 0);
    });
    auto *channelControls = new QHBoxLayout;
    rack->addLayout(channelControls);
    auto *addChannel = button(channelControls, "addChannel");
    auto *removeChannel = button(channelControls, "removeChannel");
    name_ = new QLineEdit;
    name_->setMaxLength(80);
    channelControls->addWidget(name_, 1);
    voices_ = new QComboBox;
    channelControls->addWidget(voices_);
    name_->setMinimumWidth(120);
    auto *channelMix = new QHBoxLayout;
    rack->addLayout(channelMix);
    channelMix->addStretch();
    gain_ = number(0, 100);
    pan_ = number(-100, 100);
    probability_ = number(0, 100);
    mute_ = new QCheckBox;
    solo_ = new QCheckBox;
    for (QWidget *widget : std::initializer_list<QWidget *>{gain_, pan_, probability_, mute_, solo_})
        channelMix->addWidget(widget);

    auto *pianoLayout = new QVBoxLayout(pianoHost);
    auto *pianoControls = new QHBoxLayout;
    pianoLayout->addLayout(pianoControls);
    tool_ = new QComboBox;
    velocity_ = number(1, 127, 100);
    length_ = number(1, haskap::stepsPerBar, 1);
    pianoControls->addWidget(tool_);
    pianoControls->addWidget(velocity_);
    pianoControls->addWidget(length_);
    auto *pianoEdits = new QHBoxLayout;
    pianoLayout->addLayout(pianoEdits);
    auto *down = button(pianoEdits, "down");
    auto *up = button(pianoEdits, "up");
    auto *copy = button(pianoEdits, "duplicateNotes");
    auto *erase = button(pianoEdits, "deleteNotes");
    auto *undo = button(pianoEdits, "undo");
    auto *redo = button(pianoEdits, "redo");
    auto *grid = new PianoGrid(128, haskap::stepsPerBar);
    piano_ = grid;
    piano_->setObjectName(QStringLiteral("pianoGrid"));
    grid->brush = [this](int row, int column) {
        if (tool_->currentIndex() == 3)
            setPianoCell(row, column, false, velocity_->value());
    };
    piano_->setContextMenuPolicy(Qt::CustomContextMenu);
    steps_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(piano_, &QWidget::customContextMenuRequested, this, &PatternEditor::pianoMenu);
    connect(steps_, &QWidget::customContextMenuRequested, this, &PatternEditor::channelMenu);
    piano_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    piano_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    piano_->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    piano_->horizontalHeader()->setDefaultSectionSize(34);
    piano_->verticalHeader()->setDefaultSectionSize(22);
    pianoLayout->addWidget(piano_);
    constexpr std::array notes{"C", "C♯", "D", "D♯", "E", "F", "F♯", "G", "G♯", "A", "A♯", "B"};
    for (int row = 0; row < 128; ++row) {
        const int pitch = 127 - row;
        const auto key = QString::fromUtf8(notes[pitch % 12]) + QString::number(pitch / 12 - 1);
        piano_->setVerticalHeaderItem(row, new QTableWidgetItem(key));
    }
    piano_->scrollTo(piano_->model()->index(67, 0), QAbstractItemView::PositionAtCenter);

    connect(piano_, &QTableWidget::cellClicked, this, [this](int row, int column) {
        if (tool_->currentIndex() != 2)
            setPianoCell(row, column, tool_->currentIndex() == 1, velocity_->value());
    });
    const auto selectionEdit = [this](bool duplicate) {
        const auto selected = piano_->selectionModel()->selectedIndexes();
        if (selected.empty())
            return;
        remember();
        const auto originals = channel().notes;
        for (const auto &index : selected) {
            const auto matches = [&index](const haskap::Note &note) {
                return note.pitch == 127 - index.row() && note.step == index.column();
            };
            if (!duplicate) {
                std::erase_if(channel().notes, matches);
                continue;
            }
            const auto note = std::ranges::find_if(originals, matches);
            if (note != originals.end() && note->step + note->length < haskap::stepsPerBar) {
                auto added = *note;
                added.step += added.length;
                std::erase_if(channel().notes, [&added](const auto &existing) {
                    return added.step == existing.step && added.pitch == existing.pitch;
                });
                channel().notes.push_back(added);
            }
        }
        refresh();
        emit edited();
    };
    connect(copy, &QPushButton::clicked, this, [selectionEdit] { selectionEdit(true); });
    connect(erase, &QPushButton::clicked, this, [selectionEdit] { selectionEdit(false); });
    connect(up, &QPushButton::clicked, this, [this] { transformSelection(1); });
    connect(down, &QPushButton::clicked, this, [this] { transformSelection(-1); });
    connect(undo, &QPushButton::clicked, this, &PatternEditor::undo);
    connect(redo, &QPushButton::clicked, this, &PatternEditor::redo);
    connect(new QShortcut(QKeySequence::Delete, pianoHost), &QShortcut::activated, erase, &QPushButton::click);

    connect(patternsBox_, &QComboBox::currentIndexChanged, this, [this] {
        if (!refreshing_) {
            refresh();
            emit selectionChanged();
        }
    });
    connect(steps_, &QTableWidget::currentCellChanged, this, [this](int row, int, int old, int) {
        if (!refreshing_ && row >= 0 && row != old)
            refresh();
    });
    connect(steps_, &QTableWidget::cellClicked, this, [this](int row, int column) {
        auto &target = pattern().channels.at(row);
        if (column >= target.cycleLength)
            return;
        auto &notes = target.notes;
        remember();
        if (!std::erase_if(notes, [column](const auto &note) { return note.step == column; }))
            notes.push_back({column, 60, 1, velocity_->value()});
        refresh();
        emit edited();
    });
    connect(addChannel, &QPushButton::clicked, this, [this] {
        if (pattern().channels.size() < 32) {
            remember();
            pattern().channels.emplace_back();
            refresh();
            steps_->setCurrentCell(steps_->rowCount() - 1, 0);
            emit edited();
        }
    });
    connect(removeChannel, &QPushButton::clicked, this, [this] {
        if (pattern().channels.size() > 1) {
            remember();
            pattern().channels.erase(pattern().channels.begin() + currentChannel());
            refresh();
            emit edited();
        }
    });
    const auto channelEdit = [this](auto update) {
        if (!refreshing_) {
            remember();
            update(channel());
            emit edited();
        }
    };
    const auto bind = [this, channelEdit](QSpinBox *field, int haskap::Channel::*member) {
        connect(field, &QSpinBox::valueChanged, this, [channelEdit, member](int value) {
            channelEdit([value, member](auto &target) { target.*member = value; });
        });
    };
    bind(gain_, &haskap::Channel::gain);
    bind(pan_, &haskap::Channel::pan);
    bind(probability_, &haskap::Channel::probability);
    connect(voices_, &QComboBox::currentIndexChanged, this, [channelEdit](int value) {
        channelEdit([value](auto &target) { target.voice = haskap::Voice(value); });
    });
    connect(name_, &QLineEdit::editingFinished, this, [this, channelEdit] {
        const auto text = name_->text().toStdString();
        if (text != channel().name) {
            channelEdit([&text](auto &target) { target.name = text; });
            refresh();
        }
    });
    connect(mute_, &QCheckBox::toggled, this, [channelEdit](bool value) {
        channelEdit([value](auto &target) { target.mute = value; });
    });
    connect(solo_, &QCheckBox::toggled, this, [channelEdit](bool value) {
        channelEdit([value](auto &target) { target.solo = value; });
    });
    connect(swing_, &QSpinBox::valueChanged, this, [this](int value) {
        if (!refreshing_) {
            remember();
            pattern().swing = value;
            emit edited();
        }
    });
    retranslate();
    reset();
}

int PatternEditor::currentPattern() const { return std::max(0, patternsBox_->currentIndex()); }
int PatternEditor::currentChannel() const { return std::max(0, steps_->currentRow()); }
haskap::Pattern &PatternEditor::pattern() { return patterns_.at(currentPattern()); }
haskap::Channel &PatternEditor::channel() { return pattern().channels.at(currentChannel()); }

void PatternEditor::reset()
{
    undo_.clear();
    redo_.clear();
    refreshing_ = true;
    patternsBox_->setCurrentIndex(0);
    steps_->setCurrentCell(-1, -1);
    refresh();
}

void PatternEditor::replaceChannelNotes(std::vector<haskap::Note> notes)
{
    remember();
    channel().notes = std::move(notes);
    refresh();
    emit edited();
}

void PatternEditor::remember()
{
    redo_.clear();
    undo_.push_back({patterns_, currentPattern(), currentChannel()});
    if (undo_.size() > 32)
        undo_.pop_front();
}

void PatternEditor::undo() { applyHistory(true); }
void PatternEditor::redo() { applyHistory(false); }

void PatternEditor::applyHistory(bool undo)
{
    auto &source = undo ? undo_ : redo_;
    auto &destination = undo ? redo_ : undo_;
    if (source.empty())
        return;
    destination.push_back({std::move(patterns_), currentPattern(), currentChannel()});
    auto state = std::move(source.back());
    source.pop_back();
    patterns_ = std::move(state.patterns);
    refresh();
    patternsBox_->setCurrentIndex(state.pattern);
    steps_->setCurrentCell(state.channel, 0);
    emit edited();
}

void PatternEditor::enterMidiNote(int pitch, int velocity)
{
    const int step = std::max(0, piano_->currentColumn());
    setPianoCell(127 - pitch, step, false, velocity);
}

void PatternEditor::setPianoCell(int row, int column, bool erase, int velocity)
{
    auto &notes = channel().notes;
    if (column >= channel().cycleLength && !erase)
        return;
    const auto matches = [row, column](const auto &note) { return note.pitch == 127 - row && note.step == column; };
    const auto existing = std::ranges::find_if(notes, matches);
    const haskap::Note next{column, 127 - row,
        std::min(length_->value(), haskap::stepsPerBar - column), velocity};
    if ((erase && existing == notes.end()) || (!erase && existing != notes.end() && *existing == next))
        return;
    remember();
    std::erase_if(notes, matches);
    if (!erase)
        notes.push_back(next);
    refresh();
    emit edited();
}

void PatternEditor::transformSelection(int semitones)
{
    const auto selected = piano_->selectionModel()->selectedIndexes();
    if (selected.empty())
        return;
    remember();
    auto &notes = channel().notes;
    std::vector<haskap::Note> moved;
    std::erase_if(notes, [&](auto note) {
        if (!selected.contains(piano_->model()->index(127 - note.pitch, note.step)))
            return false;
        note.pitch = std::clamp(note.pitch + semitones, 0, 127);
        moved.push_back(note);
        return true;
    });
    for (const auto &note : moved) {
        std::erase_if(notes, [&note](const auto &existing) {
            return existing.step == note.step && existing.pitch == note.pitch;
        });
        notes.push_back(note);
    }
    refresh();
    emit edited();
}

void PatternEditor::refresh()
{
    const int selectedPattern = std::min(currentPattern(), int(patterns_.size()) - 1);
    const int selectedChannel = std::min(currentChannel(), int(patterns_[selectedPattern].channels.size()) - 1);
    refreshing_ = true;
    patternsBox_->clear();
    for (std::size_t index = 0; index < patterns_.size(); ++index)
        patternsBox_->addItem(tr("Patrón %1").arg(index + 1));
    patternsBox_->setCurrentIndex(selectedPattern);
    steps_->setRowCount(int(pattern().channels.size()));
    for (int row = 0; row < steps_->rowCount(); ++row) {
        const auto &source = pattern().channels[row];
        steps_->setVerticalHeaderItem(row, new QTableWidgetItem(source.name.empty()
            ? tr("Canal %1").arg(row + 1) : QString::fromStdString(source.name)));
        for (int column = 0; column < steps_->columnCount(); ++column) {
            const bool on = std::ranges::any_of(source.notes, [column](const auto &note) { return note.step == column; });
            auto *cell = new QTableWidgetItem(on ? QStringLiteral("●") : QString{});
            cell->setTextAlignment(Qt::AlignCenter);
            if (column >= source.cycleLength)
                cell->setBackground(QColor(QStringLiteral("#292e39")));
            else if (on)
                cell->setBackground(QColor(QStringLiteral("#536dfe")));
            steps_->setItem(row, column, cell);
        }
    }
    steps_->setCurrentCell(selectedChannel, 0);
    name_->setText(QString::fromStdString(channel().name));
    voices_->setCurrentIndex(int(channel().voice));
    gain_->setValue(channel().gain);
    pan_->setValue(channel().pan);
    probability_->setValue(channel().probability);
    swing_->setValue(pattern().swing);
    mute_->setChecked(channel().mute);
    solo_->setChecked(channel().solo);
    refreshPiano();
    refreshing_ = false;
}

void PatternEditor::refreshPiano()
{
    piano_->clearSelection();
    constexpr std::array major{0, 2, 4, 5, 7, 9, 11};
    constexpr std::array minor{0, 2, 3, 5, 7, 8, 10};
    for (int row = 0; row < piano_->rowCount(); ++row) {
        const int degree = (127 - row) % 12;
        const auto &scale = scaleGuide_ == 1 ? major : minor;
        const bool highlight = scaleGuide_ != 0 && std::ranges::find(scale, degree) != scale.end();
        for (int column = 0; column < piano_->columnCount(); ++column) {
            delete piano_->takeItem(row, column);
            if (highlight) {
                auto *cell = new QTableWidgetItem;
                cell->setBackground(QColor(QStringLiteral("#24283a")));
                piano_->setItem(row, column, cell);
            }
        }
    }
    const auto &channels = pattern().channels;
    const auto paint = [this](const haskap::Note &note, bool current) {
        for (int offset = 0; offset < note.length && note.step + offset < haskap::stepsPerBar; ++offset) {
            const auto color = !current ? QStringLiteral("#333b54")
                : offset == 0 ? QStringLiteral("#7c3aed") : QStringLiteral("#514176");
            auto *cell = new QTableWidgetItem(current && offset == 0 ? QString::number(note.velocity) : QString{});
            cell->setBackground(QColor(color));
            if (current && offset == 0)
                cell->setToolTip(tr("Probabilidad: %1 % · Desplazamiento: %2 % del paso")
                    .arg(note.probability).arg(note.offset));
            cell->setTextAlignment(Qt::AlignCenter);
            piano_->setItem(127 - note.pitch, note.step + offset, cell);
        }
    };
    for (std::size_t index = 0; index < channels.size(); ++index)
        if (int(index) != currentChannel())
            for (const auto &note : channels[index].notes)
                paint(note, false);
    for (const auto &note : channel().notes)
        paint(note, true);
}

void PatternEditor::retranslate()
{
    const auto label = [](QObject *parent, const char *id, const QString &value) {
        if (auto *control = parent->findChild<QPushButton *>(QLatin1StringView(id)))
            control->setText(value);
    };
    label(this, "addPattern", tr("Añadir patrón"));
    label(this, "duplicatePattern", tr("Duplicar patrón"));
    label(this, "removePattern", tr("Eliminar patrón"));
    label(this, "addChannel", tr("Añadir canal"));
    label(this, "removeChannel", tr("Eliminar canal"));
    auto *host = piano_->parentWidget();
    label(host, "down", tr("−1 semitono"));
    label(host, "up", tr("+1 semitono"));
    label(host, "duplicateNotes", tr("Duplicar"));
    label(host, "deleteNotes", tr("Borrar"));
    label(host, "undo", tr("Deshacer"));
    label(host, "redo", tr("Rehacer"));
    refreshing_ = true;
    const auto mode = std::max(0, tool_->currentIndex());
    tool_->clear();
    tool_->addItems({tr("Lápiz"), tr("Borrador"), tr("Selección"), tr("Pincel")});
    tool_->setCurrentIndex(mode);
    voices_->clear();
    voices_->addItems({tr("Seno"), tr("Triángulo"), tr("Pulso"), tr("Percusión")});
    name_->setPlaceholderText(tr("Nombre del canal"));
    mute_->setText(tr("Silenciar"));
    solo_->setText(tr("Solo"));
    gain_->setPrefix(tr("Vol. "));
    pan_->setPrefix(tr("Pan. "));
    probability_->setPrefix(tr("Prob. "));
    swing_->setPrefix(tr("Swing "));
    velocity_->setPrefix(tr("Velocidad "));
    length_->setPrefix(tr("Duración "));
    refresh();
}

void PatternEditor::channelMenu(const QPoint &position)
{
    QMenu menu(this);
    auto *duplicate = menu.addAction(tr("Duplicar canal"));
    auto *cycle = menu.addAction(tr("Longitud del ciclo del canal…"));
    auto *up = menu.addAction(tr("Subir canal"));
    auto *down = menu.addAction(tr("Bajar canal"));
    const int underCursor = steps_->rowAt(position.y());
    const int row = underCursor < 0 ? currentChannel() : underCursor;
    auto &channels = pattern().channels;
    duplicate->setEnabled(channels.size() < 32);
    up->setEnabled(row > 0);
    down->setEnabled(row + 1 < int(channels.size()));
    auto *choice = menu.exec(steps_->viewport()->mapToGlobal(position));
    if (!choice)
        return;
    if (choice == cycle) {
        auto &target = channels.at(row);
        bool ok = false;
        const auto value = QInputDialog::getInt(this, tr("Ciclo rítmico"), tr("Pasos por ciclo"),
            target.cycleLength, 1, haskap::stepsPerBar, 1, &ok);
        if (ok && value != target.cycleLength) {
            remember();
            target.cycleLength = value;
            refresh();
            emit edited();
        }
        return;
    }
    remember();
    int target = row;
    if (choice == duplicate) {
        const auto copy = channels.at(row);
        channels.insert(channels.begin() + row + 1, copy);
        target = row + 1;
    } else {
        target = row + (choice == up ? -1 : 1);
        std::swap(channels[row], channels[target]);
    }
    refresh();
    steps_->setCurrentCell(target, 0);
    emit edited();
}

void PatternEditor::pianoMenu(const QPoint &position)
{
    QMenu menu(piano_);
    auto *major = menu.addAction(tr("Insertar acorde mayor"));
    auto *minor = menu.addAction(tr("Insertar acorde menor"));
    auto *arpeggio = menu.addAction(tr("Insertar arpegio mayor"));
    menu.addSeparator();
    auto *copy = menu.addAction(tr("Copiar selección"));
    auto *cut = menu.addAction(tr("Cortar selección"));
    auto *paste = menu.addAction(tr("Pegar notas desde este paso"));
    auto *velocityEdit = menu.addAction(tr("Aplicar velocidad a notas seleccionadas"));
    auto *vary = menu.addAction(tr("Humanizar tiempo y velocidad de la selección"));
    auto *probability = menu.addAction(tr("Probabilidad de las notas seleccionadas…"));
    auto *duration = menu.addAction(tr("Aplicar duración a notas seleccionadas"));
    auto *quantize = menu.addAction(tr("Cuantizar selección a corcheas"));
    auto *scales = menu.addMenu(tr("Guía de escala"));
    auto *chromatic = scales->addAction(tr("Cromática"));
    auto *cMajor = scales->addAction(tr("Do mayor"));
    auto *cMinor = scales->addAction(tr("Do menor"));
    const std::array scaleActions{chromatic, cMajor, cMinor};
    for (int scale = 0; scale < int(scaleActions.size()); ++scale) {
        scaleActions[scale]->setCheckable(true);
        scaleActions[scale]->setChecked(scale == scaleGuide_);
    }
    menu.addSeparator();
    auto *zoomIn = menu.addAction(tr("Acercar"));
    auto *zoomOut = menu.addAction(tr("Alejar"));
    const auto selected = piano_->selectionModel()->selectedIndexes();
    copy->setEnabled(!selected.empty());
    cut->setEnabled(!selected.empty());
    velocityEdit->setEnabled(!selected.empty());
    vary->setEnabled(!selected.empty());
    probability->setEnabled(!selected.empty());
    duration->setEnabled(!selected.empty());
    quantize->setEnabled(!selected.empty());
    const auto index = piano_->indexAt(position);
    paste->setEnabled(index.isValid() && !clipboard_.empty());
    for (auto *action : {major, minor, arpeggio})
        action->setEnabled(index.isValid() && index.row() >= 7);
    auto *choice = menu.exec(piano_->viewport()->mapToGlobal(position));
    if (!choice)
        return;
    const auto scale = std::ranges::find(scaleActions, choice);
    if (scale != scaleActions.end()) {
        scaleGuide_ = int(scale - scaleActions.begin());
        refreshPiano();
        return;
    }
    if (choice == zoomIn || choice == zoomOut) {
        const int delta = choice == zoomIn ? 1 : -1;
        auto *horizontal = piano_->horizontalHeader();
        auto *vertical = piano_->verticalHeader();
        horizontal->setDefaultSectionSize(std::clamp(horizontal->defaultSectionSize() + delta * 8, 18, 100));
        vertical->setDefaultSectionSize(std::clamp(vertical->defaultSectionSize() + delta * 4, 14, 50));
        return;
    }
    auto &notes = channel().notes;
    const auto isSelected = [this, &selected](const haskap::Note &note) {
        return selected.contains(piano_->model()->index(127 - note.pitch, note.step));
    };
    if (choice == copy || choice == cut) {
        clipboard_.clear();
        std::ranges::copy_if(notes, std::back_inserter(clipboard_), isSelected);
        if (clipboard_.empty())
            return;
        const auto start = std::ranges::min_element(clipboard_, {}, &haskap::Note::step)->step;
        for (auto &note : clipboard_)
            note.step -= start;
        if (choice == cut) {
            remember();
            std::erase_if(notes, isSelected);
            refresh();
            emit edited();
        }
        return;
    }
    if (choice == probability) {
        bool ok = false;
        const int value = QInputDialog::getInt(piano_, tr("Probabilidad de las notas"),
            tr("Probabilidad de reproducir cada nota (%)"), 100, 0, 100, 1, &ok);
        if (ok) {
            remember();
            for (auto &note : notes)
                if (isSelected(note))
                    note.probability = value;
            refresh();
            emit edited();
        }
        return;
    }
    remember();
    if (choice == paste) {
        for (auto note : clipboard_) {
            note.step += index.column();
            if (note.step >= haskap::stepsPerBar)
                continue;
            note.length = std::min(note.length, haskap::stepsPerBar - note.step);
            std::erase_if(notes, [&note](const auto &existing) {
                return existing.pitch == note.pitch && existing.step == note.step;
            });
            notes.push_back(note);
        }
        refresh();
        emit edited();
        return;
    }
    if (choice == quantize) {
        auto originals = notes;
        std::erase_if(notes, isSelected);
        for (auto note : originals) {
            if (!isSelected(note))
                continue;
            note.step = std::min((note.step + 1) / 2 * 2, haskap::stepsPerBar - 2);
            note.offset = 0;
            note.length = std::min(note.length, haskap::stepsPerBar - note.step);
            std::erase_if(notes, [&note](const auto &existing) {
                return existing.pitch == note.pitch && existing.step == note.step;
            });
            notes.push_back(note);
        }
        refresh();
        emit edited();
        return;
    }
    if (choice == velocityEdit || choice == vary || choice == duration) {
        constexpr std::array variation{-5, 3, 1, 6, -2, 2, -4};
        for (auto &note : notes) {
            if (!selected.contains(piano_->model()->index(127 - note.pitch, note.step)))
                continue;
            const auto offset = variation[(note.pitch + note.step) % variation.size()];
            if (choice == duration)
                note.length = std::min(length_->value(), haskap::stepsPerBar - note.step);
            else
                note.velocity = choice == velocityEdit ? velocity_->value()
                    : std::clamp(note.velocity + offset, 1, 127);
            if (choice == vary)
                note.offset = std::clamp(note.offset + offset, -40, 40);
        }
        refresh();
        emit edited();
        return;
    }
    const std::array chord{0, choice == minor ? 3 : 4, 7};
    for (int tone = 0; tone < int(chord.size()); ++tone) {
        const int step = index.column() + (choice == arpeggio ? tone : 0);
        if (step >= haskap::stepsPerBar)
            break;
        const int pitch = 127 - index.row() + chord[tone];
        std::erase_if(notes, [step, pitch](const auto &note) { return note.step == step && note.pitch == pitch; });
        notes.push_back({step, pitch, std::min(length_->value(), haskap::stepsPerBar - step), velocity_->value()});
    }
    refresh();
    emit edited();
}
