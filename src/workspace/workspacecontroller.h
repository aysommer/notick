#pragma once

#include "filesystem.h"
#include "projecttree.h"

#include <QDateTime>
#include <QFileSystemWatcher>
#include <QFutureWatcher>
#include <QObject>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <functional>

/**
 * Owns the project registry and coordinates the active workspace, session and file jobs.
 */
class WorkspaceController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QVariantList projects READ projects NOTIFY projectsChanged)
    Q_PROPERTY(ProjectTree *tree READ tree CONSTANT)
    Q_PROPERTY(bool workspaceVisible READ workspaceVisible NOTIFY workspaceChanged)
    Q_PROPERTY(QUrl projectFolder READ projectFolder NOTIFY workspaceChanged)
    Q_PROPERTY(QString projectName READ projectName NOTIFY workspaceChanged)
    Q_PROPERTY(bool projectAvailable READ projectAvailable NOTIFY projectAvailableChanged)
    Q_PROPERTY(QString documentPath READ documentPath NOTIFY documentChanged)
    Q_PROPERTY(QString openEntry READ openEntry NOTIFY documentChanged)
    Q_PROPERTY(QString documentText READ documentText NOTIFY documentChanged)
    Q_PROPERTY(qreal treeScroll READ treeScroll NOTIFY workspaceChanged)
    Q_PROPERTY(qreal documentScroll READ documentScroll NOTIFY documentChanged)
    Q_PROPERTY(bool restoreLastProject READ restoreLastProject WRITE setRestoreLastProject
               NOTIFY restoreLastProjectChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)

public:
    /**
     * Loads the registry and starts watching the active workspace when it opens.
     */
    explicit WorkspaceController(QObject *parent = nullptr);

    QVariantList projects() const;
    ProjectTree *tree();
    bool workspaceVisible() const;
    QUrl projectFolder() const;
    QString projectName() const;
    bool projectAvailable() const;
    QString documentPath() const;
    QString openEntry() const;
    QString documentText() const;
    qreal treeScroll() const;
    qreal documentScroll() const;
    bool restoreLastProject() const;
    void setRestoreLastProject(bool enabled);
    bool busy() const;
    QString error() const;

    /**
     * Restores the last project when the preference is enabled.
     */
    Q_INVOKABLE void start();
    /**
     * Persists the active session and returns to Projects.
     */
    Q_INVOKABLE void showProjects();
    /**
     * Registers and opens an existing project folder, or creates one first.
     */
    Q_INVOKABLE void openFolder(const QUrl &folder);
    Q_INVOKABLE void createProject(const QUrl &folder, const QString &name);
    /**
     * Opens a recent project by its stable identifier.
     */
    Q_INVOKABLE void openProject(const QString &id);
    /**
     * Replaces the root of a registered project while retaining its session.
     */
    Q_INVOKABLE void relinkProject(const QString &id, const QUrl &folder);
    /**
     * Updates the display name independently of the folder name.
     */
    Q_INVOKABLE void renameProject(const QString &id, const QString &name);
    /**
     * Opens a registered project folder in the system file manager.
     */
    Q_INVOKABLE void revealProject(const QString &id);
    /**
     * Removes the registry entry and its session.
     */
    Q_INVOKABLE void removeProject(const QString &id);

    /**
     * Loads a Markdown document in standalone or project mode.
     */
    Q_INVOKABLE void openFile(const QUrl &file);
    Q_INVOKABLE void openEntryFile(const QString &path);
    /**
     * Tracks scroll positions for the current project session.
     */
    Q_INVOKABLE void storeScroll(qreal treePosition, qreal documentPosition);
    /**
     * Persists the current session before shutdown.
     */
    Q_INVOKABLE void saveSession();
    /**
     * Rechecks the active project tree and open document.
     */
    Q_INVOKABLE void refresh();
    /**
     * Dismisses the current operation error.
     */
    Q_INVOKABLE void clearError();

    /**
     * Creates a new folder or Markdown file under the given project-relative parent.
     */
    Q_INVOKABLE void createEntry(const QString &parent, const QString &name, bool directory);
    /**
     * Renames or moves the given project-relative entry.
     */
    Q_INVOKABLE void renameEntry(const QString &path, const QString &name);
    Q_INVOKABLE void moveEntry(const QString &path, const QUrl &folder);
    /**
     * Removes the selected entry following the user's confirmation.
     */
    Q_INVOKABLE void deleteEntry(const QString &path, bool permanent);

signals:
    void projectsChanged();
    void workspaceChanged();
    void projectAvailableChanged();
    void documentChanged();
    void documentScrollRestored();
    void treeRestored();
    void restoreLastProjectChanged();
    void busyChanged();
    void errorChanged();

private:
    struct Project {
        QString id;
        QString root;
        QString name;
        QDateTime lastOpened;
        QString document;
        QStringList expanded;
        qreal treeScroll = 0;
        qreal documentScroll = 0;
    };

    struct Document {
        QString path;
        QString text;
        QString error;
    };

    /**
     * Resolves and reads a permitted Markdown file.
     */
    static Document readDocument(const QString &root, const QString &path);
    /**
     * Returns the path with an affected ancestor replaced, or the original path.
     */
    static QString rebasePath(const QString &path, const QString &from, const QString &to);

    /**
     * Starts a serialized file command and delivers its result on the UI thread.
     */
    void runCommand(std::function<WorkspaceFiles::Result()> action,
                    std::function<void(const QString &)> finished);
    void registerFolder(const QUrl &folder, const QString &name, bool create);
    Project *findProject(const QString &id);
    Project *activeProject();
    void writeProject(const Project &project);
    void activateProject(Project &project);
    void resetWorkspace();
    void setBusy(bool busy);
    void setError(const QString &error);

    void loadEntry(const QString &path, bool manual);
    void reloadDocument();
    void runScan();
    void finishScan();
    void updateWatches(const QStringList &directories);
    void relocateEntry(const QString &path, const QString &parent, const QString &name);

    QSettings m_settings;
    QList<Project> m_projects;
    ProjectTree m_tree;
    QFileSystemWatcher m_files;
    QTimer m_refreshTimer;
    QTimer m_watchFallback;
    QFutureWatcher<WorkspaceFiles::Snapshot> m_scan;
    QFutureWatcher<Document> m_documentLoad;
    QStringList m_directories;
    QString m_activeId;
    QString m_document;
    QString m_documentText;
    QString m_error;
    QString m_requestedDocument;
    QString m_pendingDocument;
    qreal m_treeScroll = 0;
    qreal m_documentScroll = 0;
    int m_workspaceVersion = 0;
    int m_scanVersion = 0;
    int m_loadVersion = 0;
    bool m_visible = false;
    bool m_available = false;
    bool m_busy = false;
    bool m_scanPending = false;
    bool m_scanning = false;
    bool m_loading = false;
    bool m_restoreTree = false;
    bool m_restoreDocument = false;
    bool m_reloadPending = false;
    bool m_manualDocumentLoad = false;
    bool m_pendingManual = false;
};
