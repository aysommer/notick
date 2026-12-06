#pragma once

#include <QSettings>
#include <QTranslator>
#include <QtQml/qqmlregistration.h>

/**
 * Owns the application language preference and keeps the active translator in sync.
 */
class AppSettings : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString languageMode READ languageMode WRITE setLanguageMode NOTIFY languageModeChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    /**
     * Returns "system", "en" or "ru" as stored in the application settings.
     */
    QString languageMode() const;

    /**
     * Stores the requested mode and applies the matching translator at once.
     */
    void setLanguageMode(const QString &mode);

    /**
     * Returns the locale whose language should be used when the mode is "system".
     */
    QLocale systemLocale() const;

signals:
    void languageModeChanged();

private:
    /**
     * Resolves the stored mode into the locale of an available translation.
     */
    QLocale resolvedLocale() const;

    /**
     * Installs the translator for the resolved locale and removes the previous one.
     */
    void applyTranslator();

    QSettings m_settings;
    QTranslator m_translator;
    QString m_installedTag;
};