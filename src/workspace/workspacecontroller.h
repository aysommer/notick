#pragma once

#include "filesystem.h"
#include "projecttree.h"
#include "documentfile.h"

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
    Q_PROPERTY(QString projectId READ projectId NOTIFY workspaceChanged)
    Q_PROPERTY(QString projectName READ projectName NOTIFY workspaceChanged)
    Q_PROPERTY(bool projectAvailable READ projectAvailable NOTIFY projectAvailableChanged)
    Q_PROPERTY(QString documentPath READ documentPath NOTIFY documentChanged)
    Q_PROPERTY(QUrl documentUrl READ documentUrl NOTIFY documentChanged)
    Q_PROPERTY(QString openEntry READ openEntry NOTIFY documentChanged)
    Q_PROPERTY(QString documentText READ documentText NOTIFY draftChanged)
    Q_PROPERTY(bool editable READ editable NOTIFY draftChanged)
    Q_PROPERTY(bool dirty READ dirty NOTIFY draftChanged)
    Q_PROPERTY(bool canUndoVisual READ canUndoVisual NOTIFY draftChanged)
    Q_PROPERTY(bool canRedoVisual READ canRedoVisual NOTIFY draftChanged)
    Q_PROPERTY(bool diskChanged READ diskChanged NOTIFY diskChangedChanged)
    Q_PROPERTY(QString conflictMessage READ conflictMessage NOTIFY conflictChanged)
    Q_PROPERTY(bool canReloadConflict READ canReloadConflict NOTIFY conflictChanged)
    Q_PROPERTY(bool canOverwriteConflict READ canOverwriteConflict NOTIFY conflictChanged)
    Q_PROPERTY(bool conflictMissing READ conflictMissing NOTIFY conflictChanged)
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
    QString projectId() const { return m_activeId; }
    bool projectAvailable() const;
    QString documentPath() const;
    QUrl documentUrl() const;
    QString openEntry() const;
    QString documentText() const;
    bool editable() const;
    bool dirty() const;
    bool canUndoVisual() const;
    bool canRedoVisual() const;
    bool diskChanged() const;
    QString conflictMessage() const;
    bool canReloadConflict() const;
    bool canOverwriteConflict() const;
    bool conflictMissing() const;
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
    Q_INVOKABLE void openFile(const QUrl &file, const QString &anchor = {});
    Q_INVOKABLE void openEntryFile(const QString &path, const QString &anchor = {});
    /**
     * Follows a link from the current Read view, with local path validation.
     */
    Q_INVOKABLE void followLink(const QString &target);
    /**
     * Updates, saves or closes the active draft.
     */
    Q_INVOKABLE void editDocument(const QString &text);
    /**
     * Changes a single Visual block in the displayed draft and records it for undo.
     * Returns an English error message when the edit could not be applied.
     */
    Q_INVOKABLE QString editVisual(const QUrl &document, const QString &source, const QString &operation,
                                  int index, const QString &kind, const QVariantMap &fields);
    Q_INVOKABLE void undoVisual();
    Q_INVOKABLE void redoVisual();
    Q_INVOKABLE void saveDocument();
    Q_INVOKABLE void closeDocument();
    Q_INVOKABLE void requestClose();
    /**
     * Applies the user's response to a pending document transition or conflict.
     */
    Q_INVOKABLE void chooseDraft(const QString &choice);
    Q_INVOKABLE void resolveConflict(const QString &choice);
    Q_INVOKABLE void saveCopy(const QUrl &file);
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
    void searchFilesChanged();
    void workspaceChanged();
    void projectAvailableChanged();
    void documentChanged();
    void draftChanged();
    void documentSaved();
    void sourceReset();
    void diskChangedChanged();
    void draftDecisionRequested();
    void conflictChanged();
    void conflictRequested();
    void closeApproved();
    void headingRequested(const QString &anchor);
    void newDocumentRequested(const QString &entry);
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

    void loadEntry(const QString &path, bool manual, const QString &anchor = {});
    void reloadDocument();
    void runScan();
    void finishScan();
    void updateWatches(const QStringList &directories);
    void relocateEntry(const QString &path, const QString &parent, const QString &name);

    /**
     * Synchronizes the editor model with a file revision and resets the Source widget.
     */
    void setDocumentContent(const DocumentFile::Loaded &document);
    void clearDocument();
    void setDiskChanged(bool changed);
    bool protectDraft(std::function<void()> resume);
    void continueAfterDraft();
    void commitDraft(const DocumentFile::Revision &expected);
    void setVisualDraft(QString raw);

    QSettings m_settings;
    QList<Project> m_projects;
    ProjectTree m_tree;
    QFileSystemWatcher m_files;
    QTimer m_refreshTimer;
    QTimer m_watchFallback;
    QFutureWatcher<WorkspaceFiles::Snapshot> m_scan;
    QFutureWatcher<DocumentFile::Loaded> m_documentLoad;
    QStringList m_directories;
    QString m_activeId;
    QString m_document;
    QString m_documentText;
    QString m_originalRaw;
    QString m_draftRaw;
    QStringList m_visualUndo;
    QStringList m_visualRedo;
    DocumentFile::Revision m_original;
    DocumentFile::Revision m_conflict;
    std::function<void()> m_afterDraft;
    QString m_error;
    QString m_requestedDocument;
    QString m_requestedAnchor;
    QString m_pendingDocument;
    QString m_pendingAnchor;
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
    bool m_diskChanged = false;
};
