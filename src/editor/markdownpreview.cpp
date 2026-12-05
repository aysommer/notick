#include "markdownpreview.h"

#include <QTextBlock>
#include <QTextDocument>
#include <QtConcurrentRun>

MarkdownPreview::MarkdownPreview(QObject *parent) : QObject(parent)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(90);
    connect(&m_timer, &QTimer::timeout, this, &MarkdownPreview::startRender);
    connect(&m_worker, &QFutureWatcher<Markdown::Page>::finished, this, [this] {
        m_busy = false;
        if (m_rendering == m_revision) {
            m_page = m_worker.result();
            emit pageChanged();
        } else if (!m_timer.isActive()) {
            startRender();
        }
    });
}

QString MarkdownPreview::html() const { return m_page.html; }
QVariantList MarkdownPreview::headings() const { return m_page.headings; }

void MarkdownPreview::update(const QString &source, const QUrl &document, const QUrl &root, bool dark)
{
    if (source == m_source && document == m_document && root == m_root && dark == m_dark)
        return;

    if (m_document != document || m_root != root) {
        m_page = {};
        emit pageChanged();
    }
    m_source = source;
    m_document = document;
    m_root = root;
    m_dark = dark;
    ++m_revision;
    m_timer.start();
}

int MarkdownPreview::headingPosition(QQuickTextDocument *document, const QString &anchor) const
{
    if (!document || !document->textDocument() || anchor.isEmpty())
        return -1;

    for (QTextBlock block = document->textDocument()->begin(); block.isValid(); block = block.next()) {
        for (auto item = block.begin(); !item.atEnd(); ++item) {
            const QTextFragment fragment = item.fragment();
            if (fragment.charFormat().anchorNames().contains(anchor))
                return fragment.position();
        }
    }
    return -1;
}

void MarkdownPreview::startRender()
{
    if (m_busy)
        return;
    m_busy = true;
    m_rendering = m_revision;
    m_worker.setFuture(QtConcurrent::run([source = m_source, document = m_document, root = m_root, dark = m_dark] {
        return Markdown::render(source, document, root, dark);
    }));
}
