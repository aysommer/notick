#include "projecttree.h"

#include <utility>

int ProjectTree::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_visible.size());
}

QVariant ProjectTree::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_visible.size())
        return {};
    const auto &entry = m_visible.at(index.row());
    switch (role) {
    case Path: return entry.path;
    case Name: return entry.name;
    case Depth: return entry.depth;
    case Directory: return entry.directory;
    case Expanded: return m_expanded.contains(entry.path);
    default: return {};
    }
}

QHash<int, QByteArray> ProjectTree::roleNames() const
{
    return {{Path, "entryPath"}, {Name, "entryName"}, {Depth, "entryDepth"},
            {Directory, "entryDirectory"}, {Expanded, "entryExpanded"}};
}

void ProjectTree::setEntries(QList<WorkspaceFiles::Entry> entries)
{
    m_entries = std::move(entries);
    updateVisible();
}

void ProjectTree::setExpandedPaths(const QStringList &paths)
{
    m_expanded = QSet<QString>(paths.begin(), paths.end());
    updateVisible();
    if (!m_visible.isEmpty())
        emit dataChanged(index(0), index(m_visible.size() - 1), {Expanded});
}

QStringList ProjectTree::expandedPaths() const
{
    QStringList paths = m_expanded.values();
    paths.sort();
    return paths;
}

void ProjectTree::setExpanded(const QString &path, bool expanded)
{
    if (m_expanded.contains(path) == expanded)
        return;
    if (expanded)
        m_expanded.insert(path);
    else
        m_expanded.remove(path);
    updateVisible();

    for (int row = 0; row < m_visible.size(); ++row) {
        if (m_visible.at(row).path == path) {
            emit dataChanged(index(row), index(row), {Expanded});
            break;
        }
    }
}

QString ProjectTree::pathAt(int row) const
{
    return row >= 0 && row < m_visible.size() ? m_visible.at(row).path : QString();
}

int ProjectTree::navigate(int row, bool right)
{
    if (row < 0 || row >= m_visible.size())
        return row;

    const auto entry = m_visible.at(row);
    if (right) {
        if (entry.directory && !m_expanded.contains(entry.path))
            setExpanded(entry.path, true);
        else if (row + 1 < m_visible.size() && m_visible.at(row + 1).depth > entry.depth)
            return row + 1;
    } else {
        if (entry.directory && m_expanded.contains(entry.path)) {
            setExpanded(entry.path, false);
        } else {
            for (int parent = row - 1; parent >= 0; --parent) {
                if (m_visible.at(parent).depth < entry.depth)
                    return parent;
            }
        }
    }
    return row;
}

void ProjectTree::updateVisible()
{
    QList<WorkspaceFiles::Entry> visible;
    int collapsedDepth = -1;
    for (const auto &entry : m_entries) {
        if (collapsedDepth >= 0 && entry.depth > collapsedDepth)
            continue;
        visible.append(entry);
        collapsedDepth = entry.directory && !m_expanded.contains(entry.path) ? entry.depth : -1;
    }

    const auto equal = [](const auto &first, const auto &second) {
        return first.path == second.path && first.directory == second.directory;
    };
    int prefix = 0;
    while (prefix < m_visible.size() && prefix < visible.size()
           && equal(m_visible.at(prefix), visible.at(prefix)))
        ++prefix;

    int suffix = 0;
    while (suffix < m_visible.size() - prefix && suffix < visible.size() - prefix
           && equal(m_visible.at(m_visible.size() - 1 - suffix), visible.at(visible.size() - 1 - suffix)))
        ++suffix;

    const int removed = int(m_visible.size()) - prefix - suffix;
    if (removed > 0) {
        beginRemoveRows({}, prefix, prefix + removed - 1);
        m_visible.remove(prefix, removed);
        endRemoveRows();
    }

    const int inserted = int(visible.size()) - prefix - suffix;
    if (inserted > 0) {
        beginInsertRows({}, prefix, prefix + inserted - 1);
        m_visible = std::move(visible);
        endInsertRows();
    }
}
