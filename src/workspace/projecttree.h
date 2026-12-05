#pragma once

#include "filesystem.h"

#include <QAbstractListModel>
#include <QSet>
#include <QtQml/qqmlregistration.h>

/**
 * Presents expanded project entries as a flat model for a virtualized ListView.
 */
class ProjectTree : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS

public:
    using QAbstractListModel::QAbstractListModel;

    /**
     * Provides the number of visible entries, or zero for a nested model index.
     */
    int rowCount(const QModelIndex &parent = {}) const override;
    /**
     * Provides an entry's display name, path, depth, directory and expansion state.
     */
    QVariant data(const QModelIndex &index, int role) const override;
    /**
     * Names the model roles consumed by the QML tree delegate.
     */
    QHash<int, QByteArray> roleNames() const override;

    /**
     * Installs a new snapshot without discarding the expanded path set.
     */
    void setEntries(QList<WorkspaceFiles::Entry> entries);
    /**
     * Loads the saved expansion state and refreshes the visible rows.
     */
    void setExpandedPaths(const QStringList &paths);
    /**
     * Returns the expanded paths to persist in the project session.
     */
    QStringList expandedPaths() const;

    /**
     * Changes the expansion of a directory.
     */
    Q_INVOKABLE void setExpanded(const QString &path, bool expanded);
    /**
     * Returns the relative path at the given row, or an empty string.
     */
    Q_INVOKABLE QString pathAt(int row) const;
    /**
     * Returns how a visible row should respond to the Right or Left key.
     */
    Q_INVOKABLE int navigate(int row, bool right);

private:
    enum Role { Path = Qt::UserRole + 1, Name, Depth, Directory, Expanded };

    /**
     * Applies the changed range of the flattened snapshot.
     */
    void updateVisible();

    QList<WorkspaceFiles::Entry> m_entries;
    QList<WorkspaceFiles::Entry> m_visible;
    QSet<QString> m_expanded;
};
