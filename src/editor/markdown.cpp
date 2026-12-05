#include "markdown.h"
#include "markdownsyntax.h"

#include "filesystem.h"

#include <QBuffer>
#include <QDir>
#include <QFileInfo>
#include <QImageReader>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QSet>
#include <QVariantMap>
#include <cmark-gfm.h>
#include <cmark-gfm-core-extensions.h>
#include <memory>

namespace Markdown {
namespace {

/**
 * Removes a leading, delimited YAML frontmatter block from the rendered body.
 */
qsizetype bodyStart(QStringView source)
{
    static const QRegularExpression frontmatter(
        QStringLiteral(R"(\A---[ \t]*\n(?:[^\n]*\n)*?(?:---|\.\.\.)[ \t]*(?:\n|\z))"));
    const auto match = frontmatter.matchView(source);
    return match.hasMatch() ? match.capturedEnd() : 0;
}

/**
 * Converts supported HTML tags to attribute-free markup and escapes other text.
 */
QString safeHtml(const QString &source)
{
    static const QRegularExpression token(QStringLiteral(R"(<!--[\s\S]*?-->|<[^>]*>)"));
    static const QRegularExpression allowed(
        QStringLiteral(R"(^</?(?:b|strong|i|em|del|s|u|code|kbd|sub|sup|br|hr|p)\s*/?>$)"),
        QRegularExpression::CaseInsensitiveOption);
    QString html;
    qsizetype position = 0;
    for (const auto &match : token.globalMatch(source)) {
        html += source.sliced(position, match.capturedStart() - position).toHtmlEscaped();
        const QString tag = match.captured();
        if (allowed.match(tag).hasMatch())
            html += tag;
        position = match.capturedEnd();
    }
    return html + source.sliced(position).toHtmlEscaped();
}

/**
 * Returns the literal text represented by an inline subtree.
 */
QString plainText(cmark_node *node)
{
    const auto type = cmark_node_get_type(node);
    if (type == CMARK_NODE_HTML_INLINE || type == CMARK_NODE_HTML_BLOCK)
        return {};
    if (const char *literal = cmark_node_get_literal(node))
        return QString::fromUtf8(literal);
    if (cmark_node_get_type(node) == CMARK_NODE_SOFTBREAK || cmark_node_get_type(node) == CMARK_NODE_LINEBREAK)
        return QStringLiteral(" ");

    QString text;
    for (auto *child = cmark_node_first_child(node); child; child = cmark_node_next(child))
        text += plainText(child);
    return text;
}

/**
 * Applies a readable palette to common code token classes.
 */
QString formattedCode(const QString &code, const QString &language, bool dark)
{
    if (language.isEmpty() || language == QStringLiteral("text") || language == QStringLiteral("plaintext"))
        return code.toHtmlEscaped();

    static const QRegularExpression tokens(QStringLiteral(
        R"((?<string>"(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*'|`[^`]*`)|(?<comment>//[^\n]*|\#[^\n]*|/\*[\s\S]*?\*/)|(?<number>\b\d+(?:\.\d+)?\b)|(?<keyword>\b(?:and|as|async|await|bool|break|case|catch|char|class|const|continue|def|delete|else|enum|export|false|float|for|from|function|if|import|in|int|let|namespace|new|None|null|private|public|return|string|struct|switch|template|this|throw|true|try|type|var|void|while|with|yield)\b))"));
    QString result;
    qsizetype position = 0;
    for (const auto &match : tokens.globalMatch(code)) {
        result += code.sliced(position, match.capturedStart() - position).toHtmlEscaped();
        QString color;
        if (match.capturedStart(QStringLiteral("string")) >= 0)
            color = dark ? QStringLiteral("#b1d6a0") : QStringLiteral("#246135");
        else if (match.capturedStart(QStringLiteral("comment")) >= 0)
            color = dark ? QStringLiteral("#aab5c2") : QStringLiteral("#5b6470");
        else if (match.capturedStart(QStringLiteral("number")) >= 0)
            color = dark ? QStringLiteral("#f1c896") : QStringLiteral("#8b450b");
        else
            color = dark ? QStringLiteral("#d7baff") : QStringLiteral("#6737a4");
        result += QStringLiteral("<span style=\"color:%1\">%2</span>").arg(color, match.captured().toHtmlEscaped());
        position = match.capturedEnd();
    }
    return result + code.sliced(position).toHtmlEscaped();
}

/**
 * Reads and rasterizes an approved local image before embedding it in rich text.
 */
QString imageMarkup(const QUrl &reference, const QUrl &document, const QUrl &root, const QString &alt)
{
    const QString file = localReference(reference, document, root);
    if (file.isEmpty())
        return alt.toHtmlEscaped();
    QImageReader reader(file);
    reader.setDecideFormatFromContent(true);
    static const QSet<QByteArray> formats = {"png", "jpeg", "gif", "webp", "bmp", "ico"};
    if (!formats.contains(reader.format()))
        return alt.toHtmlEscaped();

    const QImage image = reader.read();
    if (image.isNull())
        return alt.toHtmlEscaped();
    const QSize size = image.size().scaled(QSize(600, 800), Qt::KeepAspectRatio);
    const QImage display = image.width() > size.width() || image.height() > size.height()
        ? image.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation) : image;
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    if (!display.save(&buffer, "PNG"))
        return alt.toHtmlEscaped();
    return QStringLiteral("<img src=\"data:image/png;base64,%1\" width=\"%2\" height=\"%3\" alt=\"%4\" />")
        .arg(QString::fromLatin1(png.toBase64())).arg(display.width()).arg(display.height())
        .arg(alt.toHtmlEscaped());
}

/**
 * Embeds a themed task marker without relying on the system emoji font.
 */
QString taskMarker(bool checked, bool dark)
{
    const auto render = [](bool checked, bool dark) {
        const QColor accent(dark ? "#a2ceff" : "#175593");
        QImage image(42, 42, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.scale(3, 3);
        painter.setPen(QPen(accent, 1.25));
        if (checked)
            painter.setBrush(accent);
        painter.drawRoundedRect(QRectF(1, 1, 12, 12), 2.5, 2.5);
        if (checked) {
            painter.setPen(QPen(QColor(dark ? "#092441" : "#ffffff"), 1.5,
                                Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            QPainterPath check;
            check.moveTo(3.75, 7);
            check.lineTo(6, 9.25);
            check.lineTo(10.25, 4.75);
            painter.drawPath(check);
        }
        painter.end();

        QByteArray png;
        QBuffer buffer(&png);
        buffer.open(QIODevice::WriteOnly);
        image.save(&buffer, "PNG");
        return QStringLiteral("<img src=\"data:image/png;base64,%1\" width=\"14\" height=\"14\" alt=\"%2\" /> ")
            .arg(QString::fromLatin1(png.toBase64()), checked ? QStringLiteral("[x]") : QStringLiteral("[ ]"));
    };
    static const QString markers[2][2] = {
        {render(false, false), render(true, false)},
        {render(false, true), render(true, true)}
    };
    return markers[dark][checked];
}

/**
 * Assigns a stable heading anchor shared by Read and search.
 */
QString headingAnchor(const QString &title, QSet<QString> &anchors)
{
    static const QRegularExpression space(QStringLiteral("\\s+"));
    static const QRegularExpression punctuation(QStringLiteral("[^\\p{L}\\p{M}\\p{N}_-]"));
    QString base = title.toCaseFolded().normalized(QString::NormalizationForm_C);
    base.replace(space, QStringLiteral("-")).remove(punctuation);
    if (base.isEmpty())
        base = QStringLiteral("section");
    QString id = base;
    for (int suffix = 1; anchors.contains(id); ++suffix)
        id = base + u'-' + QString::number(suffix);
    anchors.insert(id);
    return id;
}

/**
 * Converts cmark nodes to Qt rich text. Links, images and raw HTML are emitted
 * only through their restricted rendering paths.
 */
class Renderer
{
public:
    Renderer(const QUrl &document, const QUrl &root, bool dark)
        : m_document(document), m_root(root), m_dark(dark)
    {
    }

    /**
     * Renders the syntax tree and returns its heading index.
     */
    Page page(cmark_node *node, bool wholeDocument)
    {
        const QString color = m_dark ? QStringLiteral("#edf0f5") : QStringLiteral("#1d232c");
        const QString markup = QStringLiteral("<html><body style=\"color:%1\">%2</body></html>")
            .arg(color, wholeDocument ? children(node) : renderNode(node));
        return {markup, std::move(m_headings)};
    }

private:
    /**
     * Renders a subtree in document order.
     */
    QString children(cmark_node *node)
    {
        QString content;
        for (auto *child = cmark_node_first_child(node); child; child = cmark_node_next(child))
            content += renderNode(child);
        return content;
    }

    /**
     * Assigns a stable, unique anchor to a heading.
     */
    QString heading(cmark_node *node)
    {
        const QString title = plainText(node).simplified();
        const QString id = headingAnchor(title, m_anchors);
        const int level = cmark_node_get_heading_level(node);
        m_headings.append(QVariantMap{{QStringLiteral("title"), title}, {QStringLiteral("id"), id},
                                      {QStringLiteral("level"), level}});
        return QStringLiteral("<h%1><a name=\"%2\">&#8203;</a>%3</h%1>")
            .arg(level).arg(id.toHtmlEscaped(), children(node));
    }

    /**
     * Renders a table row with explicit column alignment.
     */
    QString tableRow(cmark_node *row, cmark_node *table)
    {
        const uint8_t *alignments = cmark_gfm_extensions_get_table_alignments(table);
        const int columns = cmark_gfm_extensions_get_table_columns(table);
        const QString cell = cmark_gfm_extensions_get_table_row_is_header(row)
            ? QStringLiteral("th") : QStringLiteral("td");
        QString html = QStringLiteral("<tr>");
        int column = 0;
        for (auto *item = cmark_node_first_child(row); item; item = cmark_node_next(item), ++column) {
            const uint8_t value = alignments && column < columns ? alignments[column] : 0;
            const QString alignment = value == 'r' ? QStringLiteral("right")
                : value == 'c' ? QStringLiteral("center") : QStringLiteral("left");
            html += QStringLiteral("<%1 align=\"%2\">%3</%1>").arg(cell, alignment, children(item));
        }
        return html + QStringLiteral("</tr>");
    }

    /**
     * Renders supported block and inline node types.
     */
    QString renderNode(cmark_node *node)
    {
        const auto wrap = [this, node](const QString &tag) {
            return u'<' + tag + u'>' + children(node) + QStringLiteral("</") + tag + u'>';
        };
        const auto literal = [node] { return QString::fromUtf8(cmark_node_get_literal(node)); };
        const QByteArrayView kind(cmark_node_get_type_string(node));
        if (kind == "table") {
            QString html = QStringLiteral("<table border=\"1\" cellspacing=\"0\" cellpadding=\"6\">");
            for (auto *row = cmark_node_first_child(node); row; row = cmark_node_next(row))
                html += tableRow(row, node);
            return html + QStringLiteral("</table>");
        }
        if (kind == "tasklist") {
            const QString marker = taskMarker(cmark_gfm_extensions_get_tasklist_item_checked(node), m_dark);
            auto *first = cmark_node_first_child(node);
            if (first && cmark_node_get_type(first) == CMARK_NODE_PARAGRAPH) {
                QString html = QStringLiteral("<li>") + marker + children(first);
                for (auto *child = cmark_node_next(first); child; child = cmark_node_next(child))
                    html += renderNode(child);
                return html + QStringLiteral("</li>");
            }
            return QStringLiteral("<li>") + marker + children(node) + QStringLiteral("</li>");
        }
        if (kind == "strikethrough")
            return wrap(QStringLiteral("s"));

        switch (cmark_node_get_type(node)) {
        case CMARK_NODE_PARAGRAPH: return wrap(QStringLiteral("p"));
        case CMARK_NODE_HEADING: return heading(node);
        case CMARK_NODE_BLOCK_QUOTE: return wrap(QStringLiteral("blockquote"));
        case CMARK_NODE_ITEM: return wrap(QStringLiteral("li"));
        case CMARK_NODE_TEXT: return literal().toHtmlEscaped();
        case CMARK_NODE_EMPH: return wrap(QStringLiteral("em"));
        case CMARK_NODE_STRONG: return wrap(QStringLiteral("strong"));
        case CMARK_NODE_CODE: return QStringLiteral("<code>") + literal().toHtmlEscaped() + QStringLiteral("</code>");
        case CMARK_NODE_HTML_BLOCK:
        case CMARK_NODE_HTML_INLINE: return safeHtml(literal());
        case CMARK_NODE_LINEBREAK: return QStringLiteral("<br />");
        case CMARK_NODE_SOFTBREAK: return QStringLiteral(" ");
        case CMARK_NODE_THEMATIC_BREAK: return QStringLiteral("<hr />");
        case CMARK_NODE_LIST: {
            if (cmark_node_get_list_type(node) != CMARK_ORDERED_LIST)
                return wrap(QStringLiteral("ul"));
            return QStringLiteral("<ol start=\"%1\">%2</ol>")
                .arg(cmark_node_get_list_start(node)).arg(children(node));
        }
        case CMARK_NODE_CODE_BLOCK: {
            const QString language = QString::fromUtf8(cmark_node_get_fence_info(node)).section(u' ', 0, 0).toLower();
            return QStringLiteral("<pre style=\"background-color:%1\">%2</pre>")
                .arg(m_dark ? QStringLiteral("#2b3038") : QStringLiteral("#f1f3f5"),
                     formattedCode(literal(), language, m_dark));
        }
        case CMARK_NODE_LINK: {
            const QUrl url = linkUrl(QString::fromUtf8(cmark_node_get_url(node)));
            const QString label = children(node);
            if (url.isEmpty())
                return label;
            const QString color = m_dark ? QStringLiteral("#a7c7ff") : QStringLiteral("#244e96");
            return QStringLiteral("<a style=\"color:%1\" href=\"%2\">%3</a>")
                .arg(color, QString::fromLatin1(url.toEncoded()).toHtmlEscaped(), label);
        }
        case CMARK_NODE_IMAGE:
            return imageMarkup(linkUrl(QString::fromUtf8(cmark_node_get_url(node))),
                               m_document, m_root, plainText(node));
        default: return children(node);
        }
    }

    QUrl m_document;
    QUrl m_root;
    bool m_dark;
    QSet<QString> m_anchors;
    QVariantList m_headings;
};

}

QUrl linkUrl(const QString &target)
{
    if (target.contains(u'\n') || target.contains(u'\r') || target.contains(QChar::Null))
        return {};
    const QUrl url(target);
    if (!url.isValid())
        return {};
    if (url.isRelative() && url.authority().isEmpty() && !url.path().startsWith(u'/') && !url.path().contains(u'\\'))
        return url;
    if ((url.scheme() == QStringLiteral("http") || url.scheme() == QStringLiteral("https")) && !url.host().isEmpty())
        return url;
    if (url.scheme() == QStringLiteral("mailto") && !url.path().isEmpty())
        return url;
    return {};
}

QString localReference(const QUrl &reference, const QUrl &document, const QUrl &root)
{
    if (!reference.isRelative() || !reference.authority().isEmpty() || document.isEmpty())
        return {};
    const QString relative = reference.path(QUrl::FullyDecoded);
    if (relative.isEmpty() || QDir::isAbsolutePath(relative) || relative.contains(u'\\') || relative.contains(u':'))
        return {};
    const QString folder = QFileInfo(document.toLocalFile()).absolutePath();
    const QString allowed = root.isEmpty() ? folder : root.toLocalFile();
    const QFileInfo target(QDir(folder).absoluteFilePath(relative));
    if (!target.isFile())
        return {};
    const QString absolute = target.canonicalFilePath();
    if (absolute.isEmpty() || !WorkspaceFiles::samePath(allowed, QFileInfo(allowed).canonicalFilePath())
        || WorkspaceFiles::relativePath(allowed, absolute).isNull())
        return {};
    return absolute;
}

bool viewableAttachment(const QString &path)
{
    static const QSet<QString> types = {
        QStringLiteral("pdf"), QStringLiteral("txt"), QStringLiteral("csv"), QStringLiteral("png"),
        QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("gif"), QStringLiteral("webp"),
        QStringLiteral("bmp"), QStringLiteral("ico"), QStringLiteral("docx"), QStringLiteral("xlsx"),
        QStringLiteral("pptx"), QStringLiteral("odt"), QStringLiteral("ods"), QStringLiteral("odp")
    };
    return types.contains(QFileInfo(path).suffix().toLower());
}

Syntax parse(QStringView source)
{
    static const bool registered = [] {
        cmark_gfm_core_extensions_ensure_registered();
        return true;
    }();
    Q_UNUSED(registered)
    const auto parser = std::unique_ptr<cmark_parser, decltype(&cmark_parser_free)>(
        cmark_parser_new(CMARK_OPT_DEFAULT), &cmark_parser_free);
    for (const char *extension : {"table", "strikethrough", "autolink", "tasklist"})
        cmark_parser_attach_syntax_extension(parser.get(), cmark_find_syntax_extension(extension));
    Syntax syntax;
    syntax.bodyStart = bodyStart(source);
    const QByteArray markdown = source.sliced(syntax.bodyStart).toUtf8();
    cmark_parser_feed(parser.get(), markdown.constData(), markdown.size());
    syntax.root.reset(cmark_parser_finish(parser.get()));
    return syntax;
}

QString renderBlock(cmark_node *node, const QUrl &document, const QUrl &root, bool dark)
{
    return Renderer(document, root, dark).page(node, false).html;
}

SearchDocument searchDocument(const QString &source)
{
    auto syntax = parse(source);
    SearchDocument result;
    QSet<QString> anchors;
    Section section;
    const auto append = [&section](const QString &text) {
        const QString content = text.simplified();
        if (content.isEmpty())
            return;
        if (!section.text.isEmpty())
            section.text += u' ';
        section.text += content;
    };
    const auto visit = [&](auto &&self, cmark_node *node) -> void {
        const auto type = cmark_node_get_type(node);
        if (type == CMARK_NODE_HEADING) {
            if (!section.text.isEmpty() || !section.heading.isEmpty())
                result.sections.append(std::move(section));
            const QString title = plainText(node).simplified();
            if (result.title.isEmpty())
                result.title = title;
            section = {title, headingAnchor(title, anchors), {}};
        } else if (type == CMARK_NODE_PARAGRAPH || type == CMARK_NODE_CODE_BLOCK) {
            append(plainText(node));
        } else if (QByteArrayView(cmark_node_get_type_string(node)) == "table") {
            for (auto *row = cmark_node_first_child(node); row; row = cmark_node_next(row)) {
                for (auto *cell = cmark_node_first_child(row); cell; cell = cmark_node_next(cell))
                    append(plainText(cell));
            }
        } else if (type != CMARK_NODE_HTML_BLOCK) {
            for (auto *child = cmark_node_first_child(node); child; child = cmark_node_next(child))
                self(self, child);
        }
    };
    visit(visit, syntax.root.get());
    if (!section.text.isEmpty() || !section.heading.isEmpty())
        result.sections.append(std::move(section));
    return result;
}

Page render(const QString &source, const QUrl &document, const QUrl &root, bool dark)
{
    auto syntax = parse(source);
    return Renderer(document, root, dark).page(syntax.root.get(), true);
}

}
