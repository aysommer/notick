#include "visualmarkdown.h"

#include "markdownsyntax.h"

#include <QCoreApplication>
#include <QRegularExpression>
#include <QStringList>
#include <cmark-gfm-core-extensions.h>

namespace VisualMarkdown {
namespace {

struct Block
{
    cmark_node *node;
    qsizetype from;
    qsizetype to;
    QString kind;
    QVariantMap fields;
};

/**
 * Provides translatable errors and labels for Visual block operations.
 */
QString message(const char *text)
{
    return QCoreApplication::translate("VisualMarkdown", text);
}

/**
 * Maps top-level parser nodes to Visual block types.
 */
QString kindOf(cmark_node *node)
{
    switch (cmark_node_get_type(node)) {
    case CMARK_NODE_PARAGRAPH: return QStringLiteral("paragraph");
    case CMARK_NODE_HEADING: return QStringLiteral("heading");
    case CMARK_NODE_LIST: return QStringLiteral("list");
    case CMARK_NODE_BLOCK_QUOTE: return QStringLiteral("quote");
    case CMARK_NODE_CODE_BLOCK: return QStringLiteral("code");
    default:
        return QByteArrayView(cmark_node_get_type_string(node)) == "table" ? QStringLiteral("table") : QString();
    }
}

/**
 * Returns whether a block contains inline HTML or a construct that needs Source.
 */
bool hasRawHtml(cmark_node *node)
{
    if (cmark_node_get_type(node) == CMARK_NODE_HTML_INLINE || cmark_node_get_type(node) == CMARK_NODE_HTML_BLOCK)
        return true;
    for (auto *child = cmark_node_first_child(node); child; child = cmark_node_next(child)) {
        if (hasRawHtml(child))
            return true;
    }
    return false;
}

/**
 * Splits table cells at unescaped pipes, excluding optional outer delimiters.
 */
QStringList cells(QString row)
{
    row = row.trimmed();
    QStringList values;
    QString value;
    bool escaped = false;
    bool endsWithPipe = false;
    for (const QChar character : row) {
        endsWithPipe = character == u'|' && !escaped;
        if (endsWithPipe) {
            values.append(value.trimmed());
            value.clear();
        } else {
            value += character;
        }
        escaped = character == u'\\' && !escaped;
    }
    if (!endsWithPipe)
        values.append(value.trimmed());
    if (row.startsWith(u'|') && !values.isEmpty())
        values.removeFirst();
    return values;
}

/**
 * Extracts simple list rows from their exact source lines.
 */
QVariantMap listFields(cmark_node *node, const QStringList &lines)
{
    static const QRegularExpression itemPattern(QStringLiteral(R"(^ {0,3}(?:[-+*]|[0-9]{1,9}[.)])(?:[ \t]+|$)(.*)$)"));
    static const QRegularExpression taskPattern(QStringLiteral(R"(^\[([ xX])\](?:[ \t]+|$)(.*)$)"));
    QVariantList items;
    auto *item = cmark_node_first_child(node);
    for (const auto &line : lines) {
        const auto match = itemPattern.match(line);
        if (!item || !match.hasMatch())
            return {};
        auto *paragraph = cmark_node_first_child(item);
        if (!paragraph || cmark_node_get_type(paragraph) != CMARK_NODE_PARAGRAPH || cmark_node_next(paragraph))
            return {};
        const QString content = match.captured(1);
        const auto task = taskPattern.match(content);
        const bool isTask = QByteArrayView(cmark_node_get_type_string(item)) == "tasklist";
        if (isTask && !task.hasMatch())
            return {};
        items.append(QVariantMap{
            {QStringLiteral("text"), isTask ? task.captured(2) : content},
            {QStringLiteral("task"), isTask},
            {QStringLiteral("checked"), isTask && cmark_gfm_extensions_get_tasklist_item_checked(item)}
        });
        item = cmark_node_next(item);
    }
    if (item)
        return {};
    const bool ordered = cmark_node_get_list_type(node) == CMARK_ORDERED_LIST;
    return {{QStringLiteral("items"), items}, {QStringLiteral("ordered"), ordered},
            {QStringLiteral("start"), ordered ? cmark_node_get_list_start(node) : 1}};
}

/**
 * Extracts a single visual heading, including the text of a Setext heading.
 */
QVariantMap headingFields(cmark_node *node, const QStringList &lines)
{
    static const QRegularExpression prefix(QStringLiteral(R"(^ {0,3}#{1,6}(?:[ \t]+|$))"));
    static const QRegularExpression suffix(QStringLiteral(R"((?:^|[ \t]+)#+[ \t]*$)"));
    static const QRegularExpression setext(QStringLiteral(R"(^ {0,3}(?:=+|-+)[ \t]*$)"));
    QString heading;
    if (lines.size() == 1) {
        const auto marker = prefix.match(lines.first());
        if (!marker.hasMatch())
            return {};
        heading = lines.first().sliced(marker.capturedEnd()).remove(suffix).trimmed();
    } else {
        if (!setext.match(lines.last()).hasMatch())
            return {};
        heading = lines.mid(0, lines.size() - 1).join(u' ').trimmed();
    }
    return {{QStringLiteral("text"), heading}, {QStringLiteral("level"), cmark_node_get_heading_level(node)}};
}

/**
 * Extracts the fields only when all syntax in the selected range is represented.
 * Reference definitions and raw HTML stay available in Source.
 */
QVariantMap fields(cmark_node *node, const QString &source, const QString &kind)
{
    static const QRegularExpression definitions(QStringLiteral(R"(^ {0,3}\[[^\]\n]+\]:)"),
                                                QRegularExpression::MultilineOption);
    if (kind.isEmpty() || source.isEmpty() || definitions.match(source).hasMatch() || hasRawHtml(node))
        return {};
    if (kind == QStringLiteral("paragraph"))
        return {{QStringLiteral("text"), source}};

    const QStringList lines = source.split(u'\n');
    if (kind == QStringLiteral("heading"))
        return headingFields(node, lines);
    if (kind == QStringLiteral("list"))
        return listFields(node, lines);
    if (kind == QStringLiteral("quote")) {
        for (auto *child = cmark_node_first_child(node); child; child = cmark_node_next(child)) {
            if (cmark_node_get_type(child) != CMARK_NODE_PARAGRAPH)
                return {};
        }
        static const QRegularExpression quotePrefix(QStringLiteral(R"(^ {0,3}>[ \t]?)"));
        QStringList content;
        for (const auto &line : lines) {
            const auto marker = quotePrefix.match(line);
            if (!marker.hasMatch())
                return {};
            content.append(line.sliced(marker.capturedEnd()));
        }
        return {{QStringLiteral("text"), content.join(u'\n')}};
    }
    if (kind == QStringLiteral("code")) {
        int length = 0;
        int offset = 0;
        char marker = 0;
        if (!cmark_node_get_fenced(node, &length, &offset, &marker))
            return {};
        QString content = QString::fromUtf8(cmark_node_get_literal(node));
        if (content.endsWith(u'\n'))
            content.chop(1);
        return {{QStringLiteral("text"), content},
                {QStringLiteral("language"), QString::fromUtf8(cmark_node_get_fence_info(node))}};
    }

    const int columns = cmark_gfm_extensions_get_table_columns(node);
    const auto *alignments = cmark_gfm_extensions_get_table_alignments(node);
    if (columns <= 0 || !alignments || lines.size() < 2)
        return {};
    QVariantList align;
    QVariantList rows;
    for (int column = 0; column < columns; ++column) {
        const char value = alignments[column];
        align.append(value == 'l' ? 1 : value == 'c' ? 2 : value == 'r' ? 3 : 0);
    }
    for (qsizetype index = 0; index < lines.size(); ++index) {
        if (index == 1)
            continue;
        auto values = cells(lines[index]);
        if (values.size() > columns)
            return {};
        while (values.size() < columns)
            values.append(QString());
        QVariantList row;
        for (const auto &value : values)
            row.append(value);
        rows.append(QVariant(row));
    }
    return {{QStringLiteral("rows"), rows}, {QStringLiteral("alignments"), align}};
}

/**
 * Uses whole top-level lines as the edit range. A zero end column points
 * to the beginning of the next line, which is outside the block.
 */
QList<Block> locate(const QString &source, const Markdown::Syntax &syntax)
{
    QList<qsizetype> starts{syntax.bodyStart};
    for (qsizetype position = syntax.bodyStart; position < source.size(); ++position) {
        if (source[position] == u'\n')
            starts.append(position + 1);
    }
    QList<Block> result;
    for (auto *node = cmark_node_first_child(syntax.root.get()); node; node = cmark_node_next(node)) {
        const qsizetype start = qBound(qsizetype(0), qsizetype(cmark_node_get_start_line(node)) - 1, starts.size() - 1);
        const qsizetype endLine = cmark_node_get_end_line(node) - 1
            - (cmark_node_get_end_column(node) == 0 ? 1 : 0);
        const qsizetype end = qBound(start, endLine, starts.size() - 1);
        const qsizetype from = starts[start];
        const qsizetype to = end + 1 < starts.size() ? starts[end + 1] - 1 : source.size();
        const QString kind = kindOf(node);
        result.append({node, from, to, kind, fields(node, source.sliced(from, to - from), kind)});
    }
    for (qsizetype index = 1; index < result.size(); ++index) {
        if (result[index - 1].to >= result[index].from) {
            result[index - 1].fields.clear();
            result[index].fields.clear();
        }
    }
    return result;
}

/**
 * Compares parsed structure and values without comparing source coordinates.
 */
bool equalTrees(cmark_node *before, cmark_node *after)
{
    auto *memory = cmark_get_default_mem_allocator();
    char *left = cmark_render_xml(before, CMARK_OPT_DEFAULT);
    char *right = cmark_render_xml(after, CMARK_OPT_DEFAULT);
    const bool equal = QByteArrayView(left) == QByteArrayView(right);
    memory->free(left);
    memory->free(right);
    return equal;
}

/**
 * Escapes unescaped pipe characters inside a Visual table cell.
 */
QString tableCell(const QString &value)
{
    QString escapedValue;
    bool escaped = false;
    for (const auto character : value) {
        if (character == u'|' && !escaped)
            escapedValue += u'\\';
        escapedValue += character;
        escaped = character == u'\\' && !escaped;
    }
    return escapedValue;
}

/**
 * Serializes table cells and alignment fields into one GFM block.
 */
QString tableSource(const QVariantMap &form, QString *error)
{
    const QVariantList rows = form.value(QStringLiteral("rows")).toList();
    const QVariantList alignments = form.value(QStringLiteral("alignments")).toList();
    if (rows.isEmpty() || alignments.isEmpty()) {
        if (error)
            *error = message("Add at least one table row and column.");
        return {};
    }

    QStringList result;
    for (qsizetype index = 0; index < rows.size(); ++index) {
        const auto row = rows[index].toList();
        if (row.size() != alignments.size()) {
            if (error)
                *error = message("Each table row must have the same number of columns.");
            return {};
        }
        QStringList values;
        for (const auto &cell : row)
            values.append(tableCell(cell.toString().replace(u'\n', u' ').replace(u'\r', u' ')));
        result.append(QStringLiteral("| ") + values.join(QStringLiteral(" | ")) + QStringLiteral(" |"));
        if (index == 0) {
            QStringList divider;
            for (const auto &alignment : alignments) {
                switch (alignment.toInt()) {
                case 1: divider.append(QStringLiteral(":---")); break;
                case 2: divider.append(QStringLiteral(":---:")); break;
                case 3: divider.append(QStringLiteral("---:")); break;
                default: divider.append(QStringLiteral("---")); break;
                }
            }
            result.append(QStringLiteral("| ") + divider.join(QStringLiteral(" | ")) + QStringLiteral(" |"));
        }
    }
    return result.join(u'\n');
}

/**
 * Separates a new top-level block from existing adjacent source.
 */
QString insertion(const QString &source, qsizetype at, const QString &replacement)
{
    const auto before = QStringView(source).left(at);
    const auto after = QStringView(source).sliced(at);
    const QString left = before.isEmpty() || before.endsWith(u"\n\n") ? QString()
        : before.endsWith(u'\n') ? QStringLiteral("\n") : QStringLiteral("\n\n");
    const QString right = after.isEmpty() || after.startsWith(u"\n\n") ? QString()
        : after.startsWith(u'\n') ? QStringLiteral("\n") : QStringLiteral("\n\n");
    return left + replacement + right;
}

}

QVariantList blocks(const QString &source, const QUrl &document, const QUrl &root, bool dark)
{
    const auto syntax = Markdown::parse(source);
    const auto found = locate(source, syntax);
    QVariantList result;
    for (qsizetype index = 0; index < found.size(); ++index) {
        const auto &block = found[index];
        result.append(QVariantMap{
            {QStringLiteral("index"), int(index)}, {QStringLiteral("position"), int(block.from)},
            {QStringLiteral("kind"), block.kind},
            {QStringLiteral("fields"), block.fields},
            {QStringLiteral("editable"), !block.fields.isEmpty()},
            {QStringLiteral("html"), Markdown::renderBlock(block.node, document, root, dark)}
        });
    }
    return result;
}

QVariantMap defaults(const QString &kind)
{
    if (kind == QStringLiteral("table")) {
        return {{QStringLiteral("rows"), QVariantList{
                    QVariant(QVariantList{message("Column 1"), message("Column 2")}),
                    QVariant(QVariantList{QString(), QString()})}},
                {QStringLiteral("alignments"), QVariantList{0, 0}}};
    }
    if (kind == QStringLiteral("list")) {
        return {{QStringLiteral("items"), QVariantList{QVariantMap{
                    {QStringLiteral("text"), QString()}, {QStringLiteral("task"), false},
                    {QStringLiteral("checked"), false}}}},
                {QStringLiteral("ordered"), false}, {QStringLiteral("start"), 1}};
    }
    return {{QStringLiteral("text"), QString()}, {QStringLiteral("level"), 2},
            {QStringLiteral("language"), QString()}};
}

QString serialize(const QString &kind, const QVariantMap &form, QString *error)
{
    const auto fail = [error](const char *text) -> QString {
        if (error)
            *error = message(text);
        return {};
    };
    if (error)
        error->clear();
    const QString text = form.value(QStringLiteral("text")).toString();
    if (kind == QStringLiteral("heading")) {
        const int level = qBound(1, form.value(QStringLiteral("level")).toInt(), 6);
        if (text.trimmed().isEmpty() || text.contains(u'\n') || text.contains(u'\r'))
            return fail("Enter a heading on one line.");
        return QString(level, u'#') + u' ' + text;
    }
    if (kind == QStringLiteral("paragraph")) {
        if (text.trimmed().isEmpty())
            return fail("Enter paragraph text.");
        return text;
    }
    if (kind == QStringLiteral("quote")) {
        if (text.trimmed().isEmpty())
            return fail("Enter quote text.");
        auto lines = text.split(u'\n');
        for (auto &line : lines)
            line = line.isEmpty() ? QStringLiteral(">") : QStringLiteral("> ") + line;
        return lines.join(u'\n');
    }
    if (kind == QStringLiteral("list")) {
        QStringList lines;
        const bool ordered = form.value(QStringLiteral("ordered")).toBool();
        int number = qBound(0, form.value(QStringLiteral("start"), 1).toInt(), 999999999);
        for (const auto &entry : form.value(QStringLiteral("items")).toList()) {
            const QVariantMap item = entry.toMap();
            const QString content = item.value(QStringLiteral("text")).toString();
            if (content.trimmed().isEmpty() || content.contains(u'\n') || content.contains(u'\r'))
                return fail("Enter text on one line for each list item.");
            const QString marker = ordered ? QString::number(number) + QStringLiteral(". ") : QStringLiteral("- ");
            number = qMin(999999999, number + 1);
            const QString task = !item.value(QStringLiteral("task")).toBool() ? QString()
                : item.value(QStringLiteral("checked")).toBool() ? QStringLiteral("[x] ") : QStringLiteral("[ ] ");
            lines.append(marker + task + content);
        }
        if (lines.isEmpty())
            return fail("Add at least one list item.");
        return lines.join(u'\n');
    }
    if (kind == QStringLiteral("table"))
        return tableSource(form, error);
    if (kind == QStringLiteral("code")) {
        const QString language = form.value(QStringLiteral("language")).toString().trimmed();
        if (language.contains(u'\n') || language.contains(u'\r'))
            return fail("Enter the code language on one line.");
        const QChar marker = language.contains(u'`') ? u'~' : u'`';
        qsizetype run = 0;
        qsizetype length = 3;
        for (const auto character : text) {
            run = character == marker ? run + 1 : 0;
            length = qMax(length, run + 1);
        }
        const QString fence(length, marker);
        return fence + language + u'\n' + text + u'\n' + fence;
    }
    return fail("This block is available in Source.");
}

Edit edit(const QString &source, const QString &operation, int index, const QString &kind,
          const QVariantMap &form)
{
    const auto fail = [](const QString &error) -> Edit { return {0, 0, {}, error}; };
    const auto syntax = Markdown::parse(source);
    const auto before = locate(source, syntax);
    const bool insert = operation == QStringLiteral("insert");
    const bool remove = operation == QStringLiteral("remove");
    const bool replace = operation == QStringLiteral("replace");
    if ((!insert && !remove && !replace) || index >= before.size() || index < -1
        || (!insert && (index < 0 || before[index].fields.isEmpty()))
        || (insert && index >= 0 && before[index].fields.isEmpty()))
        return fail(message("Open this block in Source to edit its structure."));

    QString error;
    QString replacement = remove ? QString() : serialize(kind, form, &error);
    if (!error.isEmpty())
        return fail(error);
    if (replace && kind == before[index].kind && replacement == serialize(kind, before[index].fields))
        return {};

    const qsizetype from = insert ? (index < 0 ? source.size() : before[index].to) : before[index].from;
    const qsizetype to = insert ? from : before[index].to;
    const qsizetype changed = insert ? (index < 0 ? before.size() : qsizetype(index) + 1) : index;
    if (insert)
        replacement = insertion(source, from, replacement);
    const QString candidate = source.left(from) + replacement + source.sliced(to);
    const auto updated = Markdown::parse(candidate);
    const auto after = locate(candidate, updated);
    const int difference = insert ? 1 : remove ? -1 : 0;

    const QString boundaryError = message("This change would alter neighboring Markdown or create a complex block. Edit it in Source.");
    if (after.size() != before.size() + difference
        || (!remove && (after[changed].kind != kind || after[changed].fields.isEmpty()
                        || after[changed].from < from || after[changed].to > from + replacement.size())))
        return fail(boundaryError);
    for (qsizetype pos = 0; pos < before.size(); ++pos) {
        if (pos == changed && !insert)
            continue;
        const qsizetype target = pos < changed ? pos : pos + difference;
        if (!equalTrees(before[pos].node, after[target].node))
            return fail(boundaryError);
    }
    return {from, to, replacement, {}};
}

}
