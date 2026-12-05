#include "filesystem.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace WorkspaceFiles {
namespace {

/**
 * Provides the English UI messages for workspace file operations.
 */
QString message(const char *text)
{
    return QCoreApplication::translate("WorkspaceFiles", text);
}

/**
 * Checks for a filesystem link that a project operation must not traverse.
 */
bool linked(const QFileInfo &info)
{
    return info.isSymLink() || info.isJunction();
}

/**
 * Checks a filename against Windows naming restrictions.
 */
bool validName(const QString &name)
{
    static const QRegularExpression forbidden(
        QStringLiteral(R"([<>:"/\\|?*\x00-\x1f])"));
    static const QRegularExpression reserved(
        QStringLiteral(R"(^(CON|PRN|AUX|NUL|CONIN\$|CONOUT\$|COM[1-9\x{00b9}\x{00b2}\x{00b3}]|LPT[1-9\x{00b9}\x{00b2}\x{00b3}])$)"),
        QRegularExpression::CaseInsensitiveOption);
    return !name.isEmpty() && !name.endsWith(u'.') && !name.endsWith(u' ')
        && !forbidden.match(name).hasMatch()
        && !reserved.match(name.section(u'.', 0, 0).trimmed()).hasMatch();
}

/**
 * Appends a tree in display order and collects all its ordinary directories.
 */
void scanDirectory(const QString &root, const QString &relative, int depth, Snapshot &snapshot)
{
    const QString absolute = resolve(root, relative);
    if (absolute.isEmpty())
        return;

    const QDir directory(absolute);
    snapshot.directories.append(absolute);
    for (const QFileInfo &info : directory.entryInfoList(
             QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden,
             QDir::DirsFirst | QDir::Name | QDir::IgnoreCase)) {
        if (linked(info) || (!info.isDir() && (!info.isFile() || !markdownPath(info.fileName()))))
            continue;

        const QString path = relative.isEmpty() ? info.fileName() : relative + u'/' + info.fileName();
        snapshot.entries.append({path, info.fileName(), depth, info.isDir()});
        if (info.isDir())
            scanDirectory(root, path, depth + 1, snapshot);
    }
}

/**
 * Checks every descendant before permanent directory removal.
 */
bool containsLink(const QDir &directory)
{
    for (const QFileInfo &entry : directory.entryInfoList(
             QDir::AllEntries | QDir::System | QDir::Hidden | QDir::NoDotAndDotDot)) {
        if (linked(entry) || (entry.isDir() && containsLink(QDir(entry.absoluteFilePath()))))
            return true;
    }
    return false;
}

/**
 * Removes an ordinary tree while checking each path again before descending.
 */
bool removeDirectory(const QString &root, const QString &path)
{
    const QString absolute = resolve(root, path);
    if (absolute.isEmpty() || !QFileInfo(absolute).isDir())
        return false;

    const QDir directory(absolute);
    for (const QFileInfo &entry : directory.entryInfoList(
             QDir::AllEntries | QDir::System | QDir::Hidden | QDir::NoDotAndDotDot)) {
        const QString child = path + u'/' + entry.fileName();
        const QString current = resolve(root, child);
        if (current.isEmpty())
            return false;
        if (QFileInfo(current).isDir() ? !removeDirectory(root, child) : !QFile::remove(current))
            return false;
    }

    const QString current = resolve(root, path);
    return !current.isEmpty() && QDir().rmdir(current);
}

}

bool samePath(const QString &first, const QString &second)
{
#ifdef Q_OS_WIN
    return first.compare(second, Qt::CaseInsensitive) == 0;
#else
    return first == second;
#endif
}

QString canonicalDirectory(const QString &path)
{
    const QFileInfo info(path);
    return info.isDir() ? info.canonicalFilePath() : QString();
}

QString relativePath(const QString &root, const QString &absolute)
{
    const QString path = QDir(root).relativeFilePath(absolute);
    if (QDir::isAbsolutePath(path) || path == QStringLiteral("..") || path.startsWith(QStringLiteral("../")))
        return {};
    return path == QStringLiteral(".") ? QStringLiteral("") : path;
}

QString resolve(const QString &root, const QString &relative)
{
    const QFileInfo rootInfo(root);
    if (!rootInfo.isDir() || linked(rootInfo) || !samePath(root, rootInfo.canonicalFilePath()))
        return {};
    if (relative.isEmpty())
        return root;
    if (QDir::isAbsolutePath(relative) || relative.contains(u'\\'))
        return {};

    QString path = root;
    for (const QString &part : relative.split(u'/')) {
        if (part.isEmpty() || part.contains(u':')
            || part == QStringLiteral(".") || part == QStringLiteral(".."))
            return {};
        path = QDir(path).filePath(part);
        const QFileInfo info(path);
        if (!info.exists() || linked(info) || relativePath(root, info.canonicalFilePath()).isNull())
            return {};
    }
    return path;
}

bool markdownPath(const QString &path)
{
    return path.endsWith(QStringLiteral(".md"), Qt::CaseInsensitive)
        || path.endsWith(QStringLiteral(".markdown"), Qt::CaseInsensitive);
}

Snapshot scan(const QString &root)
{
    Snapshot result;
    result.available = !resolve(root, {}).isEmpty();
    if (result.available)
        scanDirectory(root, {}, 0, result);
    return result;
}

Result projectDirectory(const QString &path, const QString &name, bool create)
{
    const QString selected = canonicalDirectory(path);
    if (selected.isEmpty())
        return {{}, message("The selected folder is unavailable.")};
    if (!create)
        return {selected, {}};
    if (name.isEmpty()) {
        if (!QDir(selected).isEmpty(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot))
            return {{}, message("Select an empty folder or enter a name for a new folder.")};
        return {selected, {}};
    }
    if (!validName(name))
        return {{}, message("Enter a valid Windows folder name.")};
    const QDir parent(selected);
    if (!parent.mkdir(name))
        return {{}, message("Could not create the project folder. Check the name and permissions.")};
    const QString created = canonicalDirectory(parent.filePath(name));
    if (created.isEmpty())
        return {{}, message("The new project folder is unavailable.")};
    return {created, {}};
}

Result createEntry(const QString &root, const QString &parent, const QString &name, bool directory)
{
    const QString base = resolve(root, parent);
    if (base.isEmpty() || !QFileInfo(base).isDir())
        return {{}, message("The destination folder is unavailable.")};
    if (!validName(name))
        return {{}, message("Enter a valid Windows file or folder name.")};
    if (!directory && !markdownPath(name))
        return {{}, message("Use the .md or .markdown extension.")};

    const QString path = QDir(base).filePath(name);
    if (directory) {
        if (!QDir(base).mkdir(name))
            return {{}, message("Could not create the folder. Check for an existing name and write access.")};
    } else {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly))
            return {{}, message("Could not create the file. Check for an existing name and write access.")};
    }
    return {relativePath(root, path), {}};
}

Result relocate(const QString &root, const QString &source, const QString &destinationParent,
                const QString &name)
{
    if (source.isEmpty())
        return {{}, message("The project root cannot be moved.")};
    const QString from = resolve(root, source);
    const QString parent = resolve(root, destinationParent);
    if (from.isEmpty() || parent.isEmpty() || !QFileInfo(parent).isDir())
        return {{}, message("The item or destination is unavailable.")};
    const QFileInfo sourceInfo(from);
    if (!validName(name) || (sourceInfo.isFile() && !markdownPath(name)))
        return {{}, message("Enter a valid name and keep the Markdown extension for files.")};
    if (sourceInfo.isDir() && !relativePath(from, parent).isNull())
        return {{}, message("A folder cannot be moved into itself.")};

    const QString to = QDir(parent).filePath(name);
    const QFileInfo destinationInfo(to);
    if (from == to)
        return {source, {}};
    if (linked(destinationInfo) || (destinationInfo.exists() && !samePath(from, to)))
        return {{}, message("An item with that name already exists.")};
#ifdef Q_OS_WIN
    const QString nativeFrom = QDir::toNativeSeparators(from);
    const QString nativeTo = QDir::toNativeSeparators(to);
    const bool renamed = MoveFileExW(reinterpret_cast<LPCWSTR>(nativeFrom.utf16()),
                                     reinterpret_cast<LPCWSTR>(nativeTo.utf16()), 0);
#else
    const bool renamed = QDir().rename(from, to);
#endif
    if (!renamed)
        return {{}, message("Could not move the item. Check for an existing name and write access.")};
    return {relativePath(root, to), {}};
}

Result removeEntry(const QString &root, const QString &path, bool permanent)
{
    if (path.isEmpty())
        return {{}, message("The project root cannot be deleted.")};
    const QString absolute = resolve(root, path);
    if (absolute.isEmpty())
        return {{}, message("The item is unavailable.")};
    if (!permanent) {
        if (!QFile::moveToTrash(absolute))
            return {{}, message("Could not move the item to the Recycle Bin.")};
    } else {
        const QFileInfo info(absolute);
        if (info.isDir() && containsLink(QDir(absolute)))
            return {{}, message("This folder contains a link or junction and cannot be permanently deleted here.")};
        if (!(info.isDir() ? removeDirectory(root, path) : QFile::remove(absolute)))
            return {{}, message("Could not delete the item. Check write access.")};
    }
    return {path, {}};
}

}
