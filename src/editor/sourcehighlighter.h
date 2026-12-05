#pragma once

#include <QQuickTextDocument>
#include <QSyntaxHighlighter>
#include <QtQml/qqmlregistration.h>

/**
 * Highlights Markdown source without changing the editable text.
 */
class SourceHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT
    QML_ELEMENT

public:
    explicit SourceHighlighter(QObject *parent = nullptr);

    /**
     * Attaches the highlighter to the Source editor's text document.
     */
    Q_INVOKABLE void attach(QQuickTextDocument *document);

    /**
     * Returns the editor text with LF paragraphs, retaining nonbreaking spaces.
     */
    Q_INVOKABLE QString sourceText() const;

    /**
     * Refreshes the highlights for the selected theme.
     */
    Q_INVOKABLE void setDark(bool dark);

protected:
    void highlightBlock(const QString &text) override;

private:
    bool m_dark = false;
};
