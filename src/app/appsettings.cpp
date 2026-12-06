#include "appsettings.h"

#include <QCoreApplication>
#include <QDir>
#include <QLocale>
#include <QStandardPaths>

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
    , m_settings(QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
                     .filePath(QStringLiteral("notick-language.ini")),
                  QSettings::IniFormat)
{
    connect(this, &AppSettings::languageModeChanged, this, &AppSettings::applyTranslator);
    applyTranslator();
}

QString AppSettings::languageMode() const
{
    const QString mode = m_settings.value(QStringLiteral("Appearance/languageMode"), QStringLiteral("system")).toString();
    return mode == QStringLiteral("ru") || mode == QStringLiteral("en") ? mode : QStringLiteral("system");
}

void AppSettings::setLanguageMode(const QString &mode)
{
    const QString normalized = mode == QStringLiteral("ru") || mode == QStringLiteral("en")
        ? mode : QStringLiteral("system");
    if (languageMode() == normalized)
        return;
    m_settings.setValue(QStringLiteral("Appearance/languageMode"), normalized);
    emit languageModeChanged();
}

QLocale AppSettings::systemLocale() const
{
    return QLocale::system();
}

QLocale AppSettings::resolvedLocale() const
{
    const QString mode = languageMode();
    if (mode == QStringLiteral("ru"))
        return QLocale(QStringLiteral("ru_RU"));
    if (mode == QStringLiteral("en"))
        return QLocale(QStringLiteral("en_US"));
    return QLocale::system().language() == QLocale::Russian ? QLocale(QStringLiteral("ru_RU"))
                                                             : QLocale(QStringLiteral("en_US"));
}

void AppSettings::applyTranslator()
{
    if (!m_installedTag.isEmpty()) {
        QCoreApplication::removeTranslator(&m_translator);
        m_installedTag.clear();
    }
    const QLocale locale = resolvedLocale();
    if (locale.language() != QLocale::Russian)
        return;
    if (m_translator.load(locale, QStringLiteral("notick"), QStringLiteral("_"), QStringLiteral(":/i18n"))) {
        QCoreApplication::installTranslator(&m_translator);
        m_installedTag = locale.name();
    }
}
