#pragma once

#include <QString>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

namespace VisualMarkdown {

/**
 * Identifies a draft change by its LF-normalized source range and replacement.
 */
struct Edit
{
    qsizetype from = 0;
    qsizetype to = 0;
    QString replacement;
    QString error;
};

/**
 * Produces formatted top-level blocks with forms for round-trippable structures.
 */
QVariantList blocks(const QString &source, const QUrl &document, const QUrl &root, bool dark);

/**
 * Provides initial fields for the chosen kind of new block.
 */
QVariantMap defaults(const QString &kind);

/**
 * Serializes one block's form. Errors are returned separately from the source.
 */
QString serialize(const QString &kind, const QVariantMap &form, QString *error = nullptr);

/**
 * Validates replacement, insertion or removal against the full document tree.
 */
Edit edit(const QString &source, const QString &operation, int index, const QString &kind,
          const QVariantMap &form);

}
