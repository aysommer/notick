#include "documentfile.h"

#include "filesystem.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QSaveFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStringDecoder>
#include <QTemporaryFile>

namespace DocumentFile {
namespace {

constexpr char utf8Bom[] = "\xef\xbb\xbf";

/**
 * Provides translatable file operation errors.
 */
QString message(const char *text)
{
    return QCoreApplication::translate("DocumentFile", text);
}

/**
 * Resolves an existing note or the exact location of a missing note in a
 * verified parent directory. Existing links are only accepted at file pickup.
 */
QString location(const QString &root, const QString &path, bool picked)
{
    if (path.isEmpty() || !WorkspaceFiles::markdownPath(path))
        return {};
    if (root.isEmpty()) {
        const QFileInfo target(path);
        if (!target.isAbsolute())
            return {};
        if (picked)
            return target.isFile() ? target.canonicalFilePath() : QString();
        const QString parent = target.absolutePath();
        if (target.isSymLink() || target.isJunction()
            || !WorkspaceFiles::samePath(parent, QFileInfo(parent).canonicalFilePath()))
            return {};
        return target.absoluteFilePath();
    }

    const QString existing = WorkspaceFiles::resolve(root, path);
    if (!existing.isEmpty())
        return existing;
    const qsizetype separator = path.lastIndexOf(u'/');
    const QString name = path.sliced(separator + 1);
    if (name.contains(u':') || name.contains(u'\\') || QDir::isAbsolutePath(name))
        return {};
    const QString folder = WorkspaceFiles::resolve(root, separator < 0 ? QString() : path.left(separator));
    if (folder.isEmpty() || QDir::isAbsolutePath(path) || !QFileInfo(folder).isDir())
        return {};
    const QFileInfo missing(QDir(folder).filePath(name));
    return !missing.exists() && !missing.isSymLink() && !missing.isJunction()
        ? missing.absoluteFilePath() : QString();
}

/**
 * Reads a revision without conflating unreadable files and missing paths.
 */
Revision read(const QString &absolute)
{
    if (absolute.isEmpty())
        return {};
    const QFileInfo info(absolute);
    if (info.isSymLink() || info.isJunction())
        return {};
    if (!info.exists())
        return {Revision::Missing, {}};
    if (!info.isFile())
        return {};
    QFile file(absolute);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    QByteArray bytes = file.readAll();
    return file.error() == QFileDevice::NoError
        ? Revision{Revision::Present, std::move(bytes)} : Revision{};
}

/**
 * Maps an LF-normalized offset to its corresponding UTF-16 source offset.
 */
qsizetype rawOffset(QStringView raw, qsizetype offset)
{
    qsizetype position = 0;
    for (; offset > 0 && position < raw.size(); --offset, ++position) {
        if (raw[position] == u'\r' && position + 1 < raw.size() && raw[position + 1] == u'\n')
            ++position;
    }
    return position;
}

/**
 * Returns the exact line ending beginning at the next newline.
 */
QString endingAt(const QString &raw, qsizetype newline)
{
    if (newline < 0 || raw[newline] == u'\n')
        return QStringLiteral("\n");
    if (raw[newline] == QChar::ParagraphSeparator)
        return QString(QChar::ParagraphSeparator);
    if (newline + 1 < raw.size() && raw[newline + 1] == u'\n')
        return QStringLiteral("\r\n");
    return QStringLiteral("\r");
}

}

QString decode(const Revision &revision)
{
    if (revision.state != Revision::Present)
        return {};
    QByteArrayView bytes(revision.bytes);
    if (bytes.startsWith(utf8Bom))
        bytes = bytes.sliced(3);
    QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless
                           | QStringConverter::Flag::ConvertInitialBom);
    const QString text = decoder(bytes);
    return decoder.hasError() ? QString() : (text.isNull() ? QStringLiteral("") : text);
}

Loaded load(const QString &root, const QString &path, bool picked)
{
    const QString absolute = location(root, path, picked);
    const Revision revision = read(absolute);
    const QString entry = root.isEmpty() && !absolute.isEmpty() ? absolute : path;
    if (revision.state != Revision::Present)
        return {entry, {}, revision, message("The Markdown file is unavailable. Check its location and read access.")};
    const QString raw = decode(revision);
    if (raw.isNull())
        return {entry, {}, revision, message("The Markdown file is not valid UTF-8.")};
    return {entry, raw, revision, {}};
}

QString normalized(QString raw)
{
    return raw.replace(QStringLiteral("\r\n"), QStringLiteral("\n"))
        .replace(u'\r', u'\n').replace(QChar::ParagraphSeparator, u'\n');
}

QString applyEdit(const QString &raw, const QString &before, const QString &after)
{
    qsizetype prefix = 0;
    while (prefix < before.size() && prefix < after.size() && before[prefix] == after[prefix])
        ++prefix;
    qsizetype beforeEnd = before.size();
    qsizetype afterEnd = after.size();
    while (beforeEnd > prefix && afterEnd > prefix && before[beforeEnd - 1] == after[afterEnd - 1]) {
        --beforeEnd;
        --afterEnd;
    }

    return replaceRange(raw, prefix, beforeEnd, QStringView(after).sliced(prefix, afterEnd - prefix));
}

QString replaceRange(const QString &raw, qsizetype from, qsizetype to, QStringView replacement)
{
    const qsizetype start = rawOffset(raw, from);
    const qsizetype end = start + rawOffset(QStringView(raw).sliced(start), to - from);
    static const QRegularExpression newline(QStringLiteral("[\\r\\n\\x{2029}]"));
    qsizetype nextEnding = raw.indexOf(newline, start);
    QString preferred = endingAt(raw, nextEnding);
    if (nextEnding < 0) {
        const qsizetype previous = raw.lastIndexOf(newline);
        if (previous > 0 && raw[previous] == u'\n' && raw[previous - 1] == u'\r')
            preferred = QStringLiteral("\r\n");
        else
            preferred = endingAt(raw, previous);
    }

    QString result = raw.left(start);
    for (const QChar character : replacement) {
        if (character == u'\n') {
            if (nextEnding >= 0 && nextEnding < end) {
                preferred = endingAt(raw, nextEnding);
                nextEnding = raw.indexOf(newline,
                                        nextEnding + preferred.size());
            }
            result += preferred;
        } else {
            result += character;
        }
    }
    return result + raw.sliced(end);
}

QByteArray encode(const QString &raw, const Revision &original)
{
    QByteArray bytes = raw.toUtf8();
    if (original.bytes.startsWith(utf8Bom))
        bytes.prepend(utf8Bom);
    return bytes;
}

Saved save(const QString &root, const QString &path, const Revision &expected, const QByteArray &bytes)
{
    const QString absolute = location(root, path, false);
    QDir locks(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
    if (absolute.isEmpty())
        return {{}, {}, true};
    if (!locks.mkpath(QStringLiteral("locks")))
        return {{}, message("Could not lock the file for saving.")};
    QString lockPath = absolute;
#ifdef Q_OS_WIN
    lockPath = lockPath.toCaseFolded();
#endif
    const QByteArray key = QCryptographicHash::hash(lockPath.toUtf8(), QCryptographicHash::Sha256).toHex();
    QLockFile lock(locks.filePath(QStringLiteral("locks/") + QString::fromLatin1(key)));
    if (!lock.tryLock())
        return {{}, message("Another notick window is saving this file. Try again.")};

    const auto checkRevision = [&] {
        const QString currentPath = location(root, path, false);
        return WorkspaceFiles::samePath(currentPath, absolute) ? read(currentPath) : Revision{};
    };
    Revision current = checkRevision();
    if (current != expected)
        return {std::move(current), {}, true};

    if (expected.state == Revision::Missing) {
        const QString error = saveCopy(absolute, bytes);
        if (error.isEmpty())
            return {{Revision::Present, bytes}, {}};
        current = checkRevision();
        if (current != expected)
            return {std::move(current), {}, true};
        return {{}, error};
    }

    QSaveFile file(absolute);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        return {{}, message("Could not write the file. Check its permissions and available disk space.")};
    current = checkRevision();
    if (current != expected)
        return {std::move(current), {}, true};
    if (!file.commit())
        return {{}, message("Could not replace the file. It may be locked by another application.")};

    return {{Revision::Present, bytes}, {}};
}

QString saveCopy(const QString &path, const QByteArray &bytes)
{
    const QFileInfo destination(path);
    if (!destination.isAbsolute() || !WorkspaceFiles::markdownPath(path)
        || destination.exists() || destination.isSymLink() || destination.isJunction())
        return message("Choose a new .md or .markdown file for the copy.");
    QTemporaryFile file(destination.absoluteDir().filePath(QStringLiteral(".notick-copy-XXXXXX")));
    if (!file.open() || file.write(bytes) != bytes.size() || !file.flush()
        || !file.rename(destination.absoluteFilePath()))
        return message("Could not save the copy. Check the destination and choose an unused name.");
    file.setAutoRemove(false);
    return {};
}

}
