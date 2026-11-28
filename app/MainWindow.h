#pragma once

#include <QMainWindow>

class Localization;
class QAction;
class QActionGroup;
class QMenu;
class SessionView;

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(Localization &localization);

protected:
    void changeEvent(QEvent *event) override;

private:
    void retranslate();
    void refreshLanguages();

    Localization &localization_;
    QMenu *fileMenu_;
    QMenu *settingsMenu_;
    QMenu *languagesMenu_;
    QMenu *helpMenu_;
    QAction *quitAction_;
    QAction *aboutAction_;
    QActionGroup *languageActions_;
    SessionView *session_;
};
