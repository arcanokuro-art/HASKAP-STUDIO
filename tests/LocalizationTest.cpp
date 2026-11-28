#include "MainWindow.h"
#include "i18n/Localization.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QMenuBar>
#include <QSettings>
#include <QTemporaryDir>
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
    QSettings settings(temp.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
    QLocale::setDefault(QLocale(QStringLiteral("ja_JP")));
    {
        Localization localization(settings, catalogs);
        MainWindow window(localization);
        const auto menuTitle = [&window] { return window.menuBar()->actions().first()->text(); };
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
