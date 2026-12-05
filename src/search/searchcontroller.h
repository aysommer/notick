#pragma once

#include <QProcess>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

/**
 * Owns the active project's search process and publishes only current results.
 */
class SearchController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList results READ results NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool indexing READ indexing NOTIFY changed)
    Q_PROPERTY(bool searching READ searching NOTIFY changed)

public:
    explicit SearchController(QObject *parent = nullptr);
    ~SearchController() override;
    QVariantList results() const;
    QString status() const;
    QString error() const;
    bool indexing() const;
    bool searching() const;

    /**
     * Switches search to a registered project and starts indexing automatically.
     */
    Q_INVOKABLE void setProject(const QString &id, const QUrl &root);
    /**
     * Updates the query, discarding older responses while the user types.
     */
    Q_INVOKABLE void setQuery(const QString &query);
    /**
     * Schedules an update after a save or filesystem notification.
     */
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void retry();
    Q_INVOKABLE void rebuild();
    Q_INVOKABLE void clear();
    Q_INVOKABLE void importDictionary(const QUrl &file);

signals:
    void changed();

private:
    void start();
    void stop();
    void dispatch();
    void readMessages();
    void fail(const QString &message);

    QProcess *m_process = nullptr;
    QTimer m_debounce;
    QTimer m_poll;
    QString m_id;
    QString m_root;
    QString m_query;
    QString m_status;
    QString m_error;
    QString m_command;
    QString m_dictionary;
    QVariantList m_results;
    QByteArray m_pending;
    int m_queryId = 0;
    bool m_needsIndex = false;
    bool m_needsQuery = false;
    bool m_force = false;
    bool m_clear = false;
    bool m_ready = false;
    bool m_cleared = false;
    bool m_startFailed = false;
};
