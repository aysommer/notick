#pragma once

#include <QString>
#include <QStringView>
#include <QUrl>
#include <cmark-gfm.h>
#include <memory>

namespace Markdown {

/**
 * Owns a CommonMark tree and locates its source after optional frontmatter.
 */
struct Syntax
{
    std::unique_ptr<cmark_node, decltype(&cmark_node_free)> root{nullptr, &cmark_node_free};
    qsizetype bodyStart = 0;
};

/**
 * Parses the shared CommonMark and GFM profile used by Read and Visual.
 */
Syntax parse(QStringView source);

/**
 * Renders one parsed block with the Read mode's link and attachment policy.
 */
QString renderBlock(cmark_node *node, const QUrl &document, const QUrl &root, bool dark);

}
