#include "MainWindow.h"
#include "i18n/Localization.h"
#include "ui/PatternEditor.h"
#include "project/Project.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QMenuBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QTableWidget>
#include <QPushButton>
#include <QPixmap>
#include <cstdio>

namespace {
bool verify(bool condition, const char *message)
{
    if (!condition)
        std::fprintf(stderr, "%s\n", message);
    return condition;
}
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    if (argc != 3)
        return 1;
    QTemporaryDir temp;
    if (!temp.isValid())
        return 1;
    const auto extraCatalogs = QDir(temp.path()).filePath(QStringLiteral("catalogs"));
    if (!QDir().mkpath(extraCatalogs)
        || !QFile::copy(QString::fromLocal8Bit(argv[2]), QDir(extraCatalogs).filePath(QStringLiteral("haskap_en_US.qm"))))
        return 1;

    const QStringList catalogs{QString::fromLocal8Bit(argv[1]), extraCatalogs};
    {
        Project project;
        QWidget piano;
        PatternEditor editor(project.patterns, &piano);
        auto *steps = editor.findChild<QTableWidget *>(QStringLiteral("stepGrid"));
        auto *grid = piano.findChild<QTableWidget *>(QStringLiteral("pianoGrid"));
        if (!verify(steps && grid, "Composition panels must be present"))
            return 1;
        steps->cellClicked(0, 0);
        grid->cellClicked(65, 4);
        auto &notes = project.patterns.front().channels.front().notes;
        if (!verify(notes.size() == 2 && notes[0].pitch == 60 && notes[1].pitch == 62
                    && grid->item(67, 0) && !steps->item(0, 4)->text().isEmpty(),
                    "The rack and piano roll must share note data"))
            return 1;
        project.beats = 7;
        project.wave = temp.filePath(QStringLiteral("media/test.wav"));
        notes[1].offset = -6;
        notes[1].probability = 52;
        const auto path = temp.filePath(QStringLiteral("session.haskap"));
        saveProject(path, project);
        const auto restored = openProject(path);
        if (!verify(restored.beats == 7 && restored.wave == project.wave
                    && restored.patterns.front().channels.front().notes == notes,
                    "Project fields and notes must round-trip"))
            return 1;
        piano.findChild<QPushButton *>(QStringLiteral("undo"))->click();
        if (!verify(project.patterns.front().channels.front().notes.size() == 1
                    && !grid->item(65, 4), "Undo must refresh both panels"))
            return 1;
        piano.findChild<QPushButton *>(QStringLiteral("redo"))->click();
        if (!verify(project.patterns.front().channels.front().notes.size() == 2
                    && grid->item(65, 4), "Redo must restore the note"))
            return 1;
        grid->setCurrentCell(64, 9);
        editor.enterMidiNote(67, 78);
        const auto &midiNote = project.patterns.front().channels.front().notes.back();
        if (!verify(midiNote.pitch == 67 && midiNote.step == 9 && midiNote.velocity == 78,
                    "A MIDI key must be entered at the active step"))
            return 1;
    }
    QSettings settings(temp.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
    QLocale::setDefault(QLocale(QStringLiteral("ja_JP")));
    {
        Localization localization(settings, catalogs);
        MainWindow window(localization);
        const auto menuTitle = [&window] { return window.menuBar()->actions().first()->text(); };
        const auto screenshot = qEnvironmentVariable("HASKAP_TEST_SCREENSHOT");
        if (!screenshot.isEmpty()) {
            auto *steps = window.findChild<QTableWidget *>(QStringLiteral("stepGrid"));
            auto *grid = window.findChild<QTableWidget *>(QStringLiteral("pianoGrid"));
            steps->cellClicked(0, 0);
            steps->cellClicked(0, 8);
            grid->cellClicked(63, 2);
            grid->cellClicked(60, 4);
            grid->cellClicked(65, 12);
            window.show();
            QCoreApplication::processEvents();
            grid->scrollTo(grid->model()->index(65, 0), QAbstractItemView::PositionAtCenter);
            if (!verify(window.grab().save(screenshot), "Could not save the UI screenshot"))
                return 1;
        }
        if (!verify(localization.language() == QStringLiteral("es_MX")
                    && QLocale().name() == QStringLiteral("es_MX")
                    && menuTitle() == QStringLiteral("&Archivo"),
                    "First launch must use es_MX")
            || !verify(QCoreApplication::translate("QPlatformTheme", "Cancel") == QStringLiteral("Cancelar"),
                       "Qt standard buttons must have Spanish translations")
            || !verify(localization.selectLanguage(QStringLiteral("en_US")), "External catalog must load"))
            return 1;

        QCoreApplication::processEvents();
        if (!verify(menuTitle() == QStringLiteral("&File"), "Existing window must retranslate")
            || !verify(!localization.selectLanguage(QStringLiteral("fr_FR"))
                       && localization.language() == QStringLiteral("en_US"),
                       "An unavailable language must preserve the current choice"))
            return 1;
    }
    settings.sync();

    {
        Localization localization(settings, catalogs);
        if (!verify(localization.language() == QStringLiteral("en_US"), "Language preference must persist"))
            return 1;
    }

    Localization fallback(settings, {catalogs.first()});
    return verify(fallback.language() == QStringLiteral("es_MX"),
                  "Missing saved catalog must fall back to es_MX") ? 0 : 1;
}
