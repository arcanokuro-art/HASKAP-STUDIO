#pragma once

#include "engine/devices/Output.h"
#include "project/Project.h"

#include <QObject>

class QMainWindow;
class QLabel;
class QMenu;
class QToolBar;
class QDockWidget;
class QComboBox;
class QSpinBox;
class QProgressBar;
class QListWidget;
class QPushButton;
class QAction;
class PatternEditor;

class SessionView final : public QObject {
    Q_OBJECT
public:
    SessionView(QMainWindow &window, QMenu &fileMenu, QMenu &settingsMenu, QAction &quit);
    void retranslate();

private:
    void play(bool testTone = false);
    void loadWave();
    void fileProject(bool save);
    void midi(bool save);
    void refreshDevices();
    void refreshProject();
    void refreshLibrary();
    void refreshMeter();
    void message(const QString &text);
    QString selectFile(const QString &caption, const QString &filter, bool save) const;

    QMainWindow &window_;
    Project project_;
    haskap::Audio wave_;
    haskap::Output output_;
    std::vector<haskap::Device> devices_;
    QToolBar *transport_{};
    QMenu *viewMenu_{};
    QMenu *insertMenu_{};
    QAction *play_{};
    QAction *stop_{};
    QAction *tone_{};
    QAction *waveAction_{};
    QAction *open_{};
    QAction *save_{};
    QAction *midiIn_{};
    QAction *midiOut_{};
    QAction *scan_{};
    QDockWidget *rack_{};
    QDockWidget *piano_{};
    QDockWidget *libraryDock_{};
    QDockWidget *tracksDock_{};
    QDockWidget *mixer_{};
    QComboBox *source_{};
    QComboBox *device_{};
    QSpinBox *tempo_{};
    QSpinBox *beats_{};
    QComboBox *denominator_{};
    QSpinBox *gain_{};
    QProgressBar *peak_{};
    QProgressBar *position_{};
    QListWidget *library_{};
    QLabel *arrangement_{};
    QLabel *tracks_{};
    QLabel *meterInfo_{};
    PatternEditor *editor_{};
};
