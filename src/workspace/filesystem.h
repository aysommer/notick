#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace WorkspaceFiles {

/**
 * Describes one entry in traversal order. Paths are relative to the project root.
 */
struct Entry
{
    QString path;
    QString name;
    int depth = 0;
    bool directory = false;
};

/**
 * Holds a project tree and the directories that should be watched for changes.
 */
struct Snapshot
{
    QList<Entry> entries;
    QStringList directories;
    bool available = false;
};

/**
 * Returns the path produced by an operation or an English error message.
 */
struct Result
{
    QString path;
    QString error;
};

/**
 * Compares paths using the platform's path case rules.
 */
bool samePath(const QString &first, const QString &second);

/**
 * Returns the canonical path of an existing local directory.
 */
QString canonicalDirectory(const QString &path);

/**
 * Scans an ordinary project directory without traversing links or junctions.
 */
Snapshot scan(const QString &root);

/**
 * Registers an existing directory or creates a new project directory.
 * In create mode an empty name requires the selected directory to be empty.
 */
Result projectDirectory(const QString &path, const QString &name, bool create);

/**
 * Creates an empty Markdown file or directory under an existing project directory.
 */
Result createEntry(const QString &root, const QString &parent, const QString &name,
                   bool directory);

/**
 * Moves or renames an entry without replacing an existing entry.
 */
Result relocate(const QString &root, const QString &source, const QString &destinationParent,
                const QString &name);

/**
 * Removes an entry using the trash by default. Permanent directory removal refuses
 * to traverse links or junctions.
 */
Result removeEntry(const QString &root, const QString &path, bool permanent);

/**
 * Resolves a project-relative path without accepting linked path components.
 * An empty relative path refers to the project root.
 */
QString resolve(const QString &root, const QString &relative);

/**
 * Checks the supported Markdown file extensions.
 */
bool markdownPath(const QString &path);

/**
 * Returns a path relative to the root, or an empty string for the root itself.
 * Paths outside the project return a null QString.
 */
QString relativePath(const QString &root, const QString &absolute);

}
