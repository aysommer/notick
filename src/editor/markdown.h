#pragma once

#include <QString>
#include <QUrl>
#include <QVariantList>

namespace Markdown {

/**
 * Contains the safe Qt rich text and its ordered heading index.
 */
struct Page
{
    QString html;
    QVariantList headings;
    QVariantList blocks;
};

/**
 * Renders CommonMark and GFM into the subset understood by QTextDocument.
 */
Page render(const QString &source, const QUrl &document, const QUrl &root, bool dark);

/**
 * Parses a supported hyperlink without interpreting it as an executable URL.
 */
QUrl linkUrl(const QString &target);

/**
 * Resolves a relative Markdown reference to a file in the permitted area.
 */
QString localReference(const QUrl &reference, const QUrl &document, const QUrl &root);

/**
 * Returns whether a local attachment can be handed to the system viewer.
 */
bool viewableAttachment(const QString &path);

}
