#include "sourcehighlighter.h"

#include <QRegularExpression>
#include <QTextDocument>

SourceHighlighter::SourceHighlighter(QObject *parent) : QSyntaxHighlighter(parent)
{
}

void SourceHighlighter::attach(QQuickTextDocument *source)
{
    setDocument(source ? source->textDocument() : nullptr);
}

QString SourceHighlighter::sourceText() const
{
    return document() ? document()->toRawText().replace(QChar::ParagraphSeparator, u'\n') : QString();
}

void SourceHighlighter::setDark(bool dark)
{
    if (m_dark != dark) {
        m_dark = dark;
        rehighlight();
    }
}

void SourceHighlighter::highlightBlock(const QString &text)
{
    static const QRegularExpression fence(QStringLiteral(R"(^ {0,3}(`{3,}|~{3,})(.*)$)"));
    static const QRegularExpression heading(QStringLiteral(R"(^ {0,3}#{1,6}(?:\s|$).*)"));
    static const QRegularExpression marker(QStringLiteral(R"(^\s*(?:>|[-*+](?:\s+\[[ xX]\])?|\d+[.)])(?=\s|$))"));
    static const QRegularExpression inlineCode(QStringLiteral(R"(`+[^`]+`+)"));
    static const QRegularExpression link(QStringLiteral(R"(!?\[[^\]]+\](?:\([^\n)]*\)|\[[^\]]*\]))"));
    static const QRegularExpression emphasis(QStringLiteral(R"((\*\*|__|~~|\*|_).+?\1)"));

    QTextCharFormat accent;
    accent.setForeground(m_dark ? QColor("#a7c7ff") : QColor("#244e96"));
    QTextCharFormat code;
    code.setForeground(m_dark ? QColor("#b1d6a0") : QColor("#246135"));
    QTextCharFormat strong;
    strong.setForeground(m_dark ? QColor("#d7baff") : QColor("#6737a4"));
    strong.setFontWeight(QFont::DemiBold);

    const int previous = previousBlockState();
    const auto opening = fence.match(text);
    if (previous > 0) {
        setFormat(0, text.size(), code);
        int state = previous;
        if (opening.hasMatch()) {
            const QString marker = opening.captured(1);
            const int type = marker.startsWith(u'~') ? 1 : 0;
            if (previous % 2 == type && marker.size() >= previous / 2 && opening.captured(2).trimmed().isEmpty())
                state = 0;
        }
        setCurrentBlockState(state);
        return;
    }
    setCurrentBlockState(0);
    if (opening.hasMatch()) {
        const QString marker = opening.captured(1);
        setCurrentBlockState(int(marker.size()) * 2 + (marker.startsWith(u'~') ? 1 : 0));
        setFormat(0, text.size(), code);
        return;
    }

    const auto apply = [this, &text](const QRegularExpression &pattern, const QTextCharFormat &format) {
        for (const auto &match : pattern.globalMatch(text))
            setFormat(match.capturedStart(), match.capturedLength(), format);
    };
    apply(heading, strong);
    apply(marker, accent);
    apply(emphasis, strong);
    apply(link, accent);
    apply(inlineCode, code);
}
