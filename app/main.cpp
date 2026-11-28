#include "MainWindow.h"
#include "i18n/Localization.h"

#include <QApplication>
#include <QSettings>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Zaskar Startup"));
    QCoreApplication::setApplicationName(QStringLiteral("Haskap Studio"));
    QSettings settings;
    Localization localization(settings, Localization::defaultCatalogDirectories());
    MainWindow window(localization);
    window.show();
    return app.exec();
}
