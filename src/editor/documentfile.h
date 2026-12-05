#pragma once

#include <QByteArray>
#include <QString>
#include <QStringView>

namespace DocumentFile {

/**
 * Records the exact bytes seen on disk, including the case of a missing file.
 */
struct Revision
{
    enum State { Unavailable, Missing, Present };

    State state = Unavailable;
    QByteArray bytes;

    bool operator==(const Revision &) const = default;
};

/**
 * Carries a file read together with the source text before newline normalization.
 */
struct Loaded
{
    QString path;
    QString raw;
    Revision revision;
    QString error;
};

/**
 * Reports a completed write, a newer disk revision, or an I/O error.
 */
struct Saved
{
    Revision revision;
    QString error;
    bool conflict = false;
};

/**
 * Resolves the selected file and reads it as UTF-8. A standalone file picker
 * may follow a link when it first opens a file.
 */
Loaded load(const QString &root, const QString &path, bool picked = false);

/**
 * Converts line endings to the editor's LF representation.
 */
QString normalized(QString raw);

/**
 * Applies an editor text change while retaining surrounding source line endings.
 */
QString applyEdit(const QString &raw, const QString &before, const QString &after);

/**
 * Replaces one LF-normalized source range without changing surrounding bytes.
 */
QString replaceRange(const QString &raw, qsizetype from, qsizetype to, QStringView replacement);

/**
 * Encodes a draft using the original file's BOM convention.
 */
QByteArray encode(const QString &raw, const Revision &original);

/**
 * Decodes a present revision, returning a null string for invalid UTF-8.
 */
QString decode(const Revision &revision);

/**
 * Rechecks the expected disk revision and atomically writes the new bytes.
 */
Saved save(const QString &root, const QString &path, const Revision &expected, const QByteArray &bytes);

/**
 * Saves a copy alongside a temporary file and never replaces an existing item.
 */
QString saveCopy(const QString &path, const QByteArray &bytes);

}
