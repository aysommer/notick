#pragma once

#include "markdown.h"

#include <QFutureWatcher>
#include <QQuickTextDocument>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

/**
 * Produces a preview on a worker thread and discards results for older drafts.
 */
class MarkdownPreview : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString html READ html NOTIFY pageChanged)
    Q_PROPERTY(QVariantList headings READ headings NOTIFY pageChanged)
    Q_PROPERTY(QVariantList blocks READ blocks NOTIFY pageChanged)
    Q_PROPERTY(bool current READ current NOTIFY currentChanged)

public:
    explicit MarkdownPreview(QObject *parent = nullptr);

    QString html() const;
    QVariantList headings() const;
    QVariantList blocks() const;
    bool current() const;

    /**
     * Queues the current draft and its attachment resolution context.
     */
    Q_INVOKABLE void update(const QString &source, const QUrl &document, const QUrl &root, bool dark,
                            bool visual = false);
    /**
     * Provides the initial fields and source preview for a Visual block form.
     */
    Q_INVOKABLE QVariantMap blockDefaults(const QString &kind) const;
    Q_INVOKABLE QString blockSource(const QString &kind, const QVariantMap &fields) const;

    /**
     * Finds the character position of a generated heading anchor.
     */
    Q_INVOKABLE int headingPosition(QQuickTextDocument *document, const QString &anchor) const;

signals:
    void pageChanged();
    void currentChanged();

private:
    void startRender();

    QTimer m_timer;
    QFutureWatcher<Markdown::Page> m_worker;
    Markdown::Page m_page;
    QString m_source;
    QUrl m_document;
    QUrl m_root;
    quint64 m_revision = 0;
    quint64 m_rendering = 0;
    quint64 m_published = 0;
    bool m_dark = false;
    bool m_visual = false;
    bool m_busy = false;
};
