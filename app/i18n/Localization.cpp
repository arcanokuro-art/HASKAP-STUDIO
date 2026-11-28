#include "i18n/Localization.h"

#include <QCoreApplication>
#include <QDir>
#include <QLocale>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTranslator>
#include <utility>

namespace {
const QString languageKey = QStringLiteral("interface/language");
}

Localization::Localization(QSettings &settings, QStringList catalogDirectories)
    : settings_(settings), directories_(std::move(catalogDirectories))
{
    const auto savedLanguage = settings_.value(languageKey, defaultLanguage()).toString();
    if (!availableLanguages().contains(savedLanguage) || !activate(savedLanguage))
        activate(defaultLanguage());
}

Localization::~Localization() = default;

QString Localization::defaultLanguage()
{
    return QStringLiteral("es_MX");
}

QStringList Localization::defaultCatalogDirectories()
{
    return {QCoreApplication::applicationDirPath() + QStringLiteral("/translations"),
            QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
                + QStringLiteral("/translations")};
}

QStringList Localization::availableLanguages() const
{
    static const QRegularExpression pattern(
        QStringLiteral(R"(^haskap_([a-z]{2,3}(?:_[A-Z][a-z]{3})?(?:_(?:[A-Z]{2}|[0-9]{3}))?)\.qm$)"));
    QStringList languages{defaultLanguage()};
    for (const auto &directory : directories_) {
        for (const auto &file : QDir(directory).entryList({QStringLiteral("haskap_*.qm")}, QDir::Files)) {
            const auto match = pattern.match(file);
            if (match.hasMatch() && QLocale(match.captured(1)).language() != QLocale::C)
                languages.append(match.captured(1));
        }
    }
    languages.removeDuplicates();
    languages.sort();
    return languages;
}

QString Localization::language() const
{
    return language_;
}

bool Localization::selectLanguage(const QString &language)
{
    if (!availableLanguages().contains(language) || !activate(language))
        return false;
    settings_.setValue(languageKey, language);
    return true;
}

std::unique_ptr<QTranslator> Localization::load(const QString &fileName) const
{
    for (const auto &directory : directories_) {
        auto translator = std::make_unique<QTranslator>();
        if (translator->load(QDir(directory).filePath(fileName)) && !translator->isEmpty())
            return translator;
    }
    return {};
}

bool Localization::activate(const QString &language)
{
    if (language == language_)
        return true;

    auto appTranslator = load(QStringLiteral("haskap_%1.qm").arg(language));
    if (!appTranslator && language != defaultLanguage())
        return false;

    const QLocale locale(language);
    auto qtTranslator = load(QStringLiteral("qtbase_%1.qm").arg(language));
    if (!qtTranslator)
        qtTranslator = load(QStringLiteral("qtbase_%1.qm").arg(language.section(u'_', 0, 0)));

    language_ = language;
    QLocale::setDefault(locale);
    if (appTranslator_)
        QCoreApplication::removeTranslator(appTranslator_.get());
    if (qtTranslator_)
        QCoreApplication::removeTranslator(qtTranslator_.get());
    qtTranslator_ = std::move(qtTranslator);
    appTranslator_ = std::move(appTranslator);
    if (qtTranslator_)
        QCoreApplication::installTranslator(qtTranslator_.get());
    if (appTranslator_)
        QCoreApplication::installTranslator(appTranslator_.get());
    return true;
}
