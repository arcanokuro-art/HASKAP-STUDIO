#include "MainWindow.h"
#include "i18n/Localization.h"
#include "ui/SessionView.h"

#include <QActionGroup>
#include <QEvent>
#include <QLocale>
#include <QMenuBar>
#include <QMessageBox>
#include <QPalette>
#include <QStatusBar>

namespace {
const QString studioName = QStringLiteral("Haskap Studio");
const QString engineName = QStringLiteral("Haskap Audio Engine");
}

MainWindow::MainWindow(Localization &localization)
    : localization_(localization),
      fileMenu_(menuBar()->addMenu(QString{})),
      settingsMenu_(menuBar()->addMenu(QString{})),
      languagesMenu_(settingsMenu_->addMenu(QString{})),
      helpMenu_(menuBar()->addMenu(QString{})),
      quitAction_(fileMenu_->addAction(QString{})),
      aboutAction_(helpMenu_->addAction(QString{})),
      languageActions_(new QActionGroup(languagesMenu_)),
      session_(new SessionView(*this, *fileMenu_, *settingsMenu_, *quitAction_))
{
    setWindowTitle(studioName);
    resize(1420, 840);
    auto colors = palette();
    colors.setColor(QPalette::Window, QColor(QStringLiteral("#181c25")));
    colors.setColor(QPalette::Base, QColor(QStringLiteral("#181c25")));
    colors.setColor(QPalette::AlternateBase, QColor(QStringLiteral("#292e39")));
    colors.setColor(QPalette::Button, QColor(QStringLiteral("#292e39")));
    colors.setColor(QPalette::ButtonText, Qt::white);
    colors.setColor(QPalette::Text, Qt::white);
    colors.setColor(QPalette::WindowText, Qt::white);
    colors.setColor(QPalette::Highlight, QColor(QStringLiteral("#536dfe")));
    setPalette(colors);
    setStyleSheet(QStringLiteral("QMainWindow, QDockWidget { background: #090D16; color: white; }"
        "QDockWidget > QWidget, QToolBar, QMenuBar, QMenu, QStatusBar { background: #181C25; color: white; }"
        "QLabel { color: white; } QTableView, QListWidget { background: #181C25; color: white; gridline-color: #292E39; }"
        "QHeaderView::section { background: #292E39; color: white; padding: 3px; border: 0; }"
        "QHeaderView, QTableCornerButton::section { background: #292E39; }"
        "QCheckBox { color: white; }"
        "QPushButton, QLineEdit, QComboBox, QSpinBox { background: #292E39; color: white; }"
        "QProgressBar { background: #292E39; color: white; border: 0; }"
        "QProgressBar::chunk { background: #22C55E; }"
        "QToolButton { color: white; } QToolButton:hover, QMenu::item:selected { background: #536DFE; }"));
    quitAction_->setMenuRole(QAction::QuitRole);
    aboutAction_->setMenuRole(QAction::AboutRole);
    connect(quitAction_, &QAction::triggered, this, &QWidget::close);
    connect(aboutAction_, &QAction::triggered, this, [this] {
        QMessageBox::about(this, tr("Acerca de %1").arg(studioName),
            tr("%1 es una estación de trabajo de audio digital en desarrollo.\nMotor de audio: %2.")
                .arg(studioName, engineName));
    });
    connect(languagesMenu_, &QMenu::aboutToShow, this, &MainWindow::refreshLanguages);
    retranslate();
}

void MainWindow::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        retranslate();
}

void MainWindow::retranslate()
{
    fileMenu_->setTitle(tr("&Archivo"));
    settingsMenu_->setTitle(tr("&Configuración"));
    languagesMenu_->setTitle(tr("&Idioma"));
    helpMenu_->setTitle(tr("Ay&uda"));
    quitAction_->setText(tr("&Salir"));
    aboutAction_->setText(tr("&Acerca de %1").arg(studioName));
    statusBar()->showMessage(tr("Versión en desarrollo"));
    session_->retranslate();
}

void MainWindow::refreshLanguages()
{
    languagesMenu_->clear();
    for (const auto &language : localization_.availableLanguages()) {
        const QLocale locale(language);
        const auto label = language == Localization::defaultLanguage()
            ? tr("Español (México)")
            : tr("%1 (%2)").arg(locale.nativeLanguageName(), language);
        auto *action = languagesMenu_->addAction(label);
        languageActions_->addAction(action);
        action->setCheckable(true);
        action->setChecked(language == localization_.language());
        connect(action, &QAction::triggered, this, [this, language] {
            if (!localization_.selectLanguage(language))
                QMessageBox::warning(this, studioName,
                    tr("No se pudo cargar el idioma %1.").arg(language));
        });
    }
}
