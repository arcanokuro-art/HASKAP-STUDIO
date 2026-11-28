#pragma once

#include <QString>
#include <QStringList>
#include <memory>

class QSettings;
class QTranslator;

class Localization final {
public:
    Localization(QSettings &settings, QStringList catalogDirectories);
    ~Localization();

    static QString defaultLanguage();
    static QStringList defaultCatalogDirectories();
    QStringList availableLanguages() const;
    QString language() const;
    bool selectLanguage(const QString &language);

private:
    std::unique_ptr<QTranslator> load(const QString &fileName) const;
    bool activate(const QString &language);

    QSettings &settings_;
    QStringList directories_;
    QString language_;
    std::unique_ptr<QTranslator> qtTranslator_;
    std::unique_ptr<QTranslator> appTranslator_;
};
