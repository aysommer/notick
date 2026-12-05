#include "workspacecontroller.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QStandardPaths>
#include <QUuid>
#include <QtConcurrentRun>
#include <algorithm>
#include <cmath>
#include <utility>

using namespace WorkspaceFiles;

namespace {

/**
 * Returns the app-specific settings file in the user's local data directory.
 */
QString settingsPath()
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
        .filePath(QStringLiteral("workspace.ini"));
}

/**
 * Returns the ordinary directory available at the stored project path.
 */
bool projectExists(const QString &root)
{
    return !WorkspaceFiles::resolve(root, {}).isEmpty();
}

}

WorkspaceController::WorkspaceController(QObject *parent)
    : QObject(parent)
    , m_settings(settingsPath(), QSettings::IniFormat)
{
    m_settings.beginGroup(QStringLiteral("projects"));
    for (const QString &id : m_settings.childGroups()) {
        m_settings.beginGroup(id);
        const QString root = m_settings.value(QStringLiteral("root")).toString();
        if (!root.isEmpty()) {
            m_projects.append({id, root, m_settings.value(QStringLiteral("name")).toString(),
                               m_settings.value(QStringLiteral("lastOpened")).toDateTime(),
                               m_settings.value(QStringLiteral("document")).toString(),
                               m_settings.value(QStringLiteral("expanded")).toStringList(),
                               m_settings.value(QStringLiteral("treeScroll")).toReal(),
                               m_settings.value(QStringLiteral("documentScroll")).toReal()});
        }
        m_settings.endGroup();
    }
    m_settings.endGroup();

    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(120);
    connect(&m_refreshTimer, &QTimer::timeout, this, &WorkspaceController::refresh);
    connect(&m_files, &QFileSystemWatcher::directoryChanged, &m_refreshTimer, qOverload<>(&QTimer::start));
    connect(&m_files, &QFileSystemWatcher::fileChanged, &m_refreshTimer, qOverload<>(&QTimer::start));
    connect(&m_scan, &QFutureWatcher<Snapshot>::finished, this, &WorkspaceController::finishScan);
    m_watchFallback.setInterval(5000);
    connect(&m_watchFallback, &QTimer::timeout, this, &WorkspaceController::refresh);

    connect(&m_documentLoad, &QFutureWatcher<DocumentFile::Loaded>::finished, this, [this] {
        const auto result = m_documentLoad.result();
        m_loading = false;
        const bool current = m_loadVersion == m_workspaceVersion;
        const bool manual = m_manualDocumentLoad;
        const QString anchor = std::exchange(m_requestedAnchor, QString());
        m_requestedDocument.clear();

        if (current && !manual && dirty()) {
            setDiskChanged(result.revision != m_original);
        } else if (current && result.error.isEmpty()) {
            const bool openedDifferentFile = m_document != result.path;
            if (openedDifferentFile)
                m_documentScroll = 0;
            if (openedDifferentFile || result.revision != m_original)
                setDocumentContent(result);
            else
                setDiskChanged(false);
            if (std::exchange(m_restoreDocument, false) || openedDifferentFile)
                emit documentScrollRestored();
            if (!anchor.isEmpty())
                emit headingRequested(anchor);
        } else if (current) {
            setError(result.error);
            if (!manual && !editable()) {
                clearDocument();
            } else if (!manual) {
                setDiskChanged(true);
            }
        }

        if (manual)
            setBusy(false);
        updateWatches(m_directories);
        const QString pending = std::exchange(m_pendingDocument, QString());
        const QString pendingAnchor = std::exchange(m_pendingAnchor, QString());
        const bool pendingManual = std::exchange(m_pendingManual, false);
        const bool reload = std::exchange(m_reloadPending, false);
        if (!pending.isEmpty())
            loadEntry(pending, pendingManual, pendingAnchor);
        else if (reload)
            reloadDocument();
    });
}

QVariantList WorkspaceController::projects() const
{
    QList<Project> ordered = m_projects;
    std::sort(ordered.begin(), ordered.end(), [](const Project &first, const Project &second) {
        return first.lastOpened > second.lastOpened;
    });

    QVariantList items;
    for (const auto &project : ordered) {
        items.append(QVariantMap{
            {QStringLiteral("id"), project.id},
            {QStringLiteral("name"), project.name},
            {QStringLiteral("path"), QDir::toNativeSeparators(project.root)},
            {QStringLiteral("available"), projectExists(project.root)},
            {QStringLiteral("lastOpened"), QLocale().toString(project.lastOpened.toLocalTime(), QLocale::ShortFormat)}
        });
    }
    return items;
}

ProjectTree *WorkspaceController::tree() { return &m_tree; }
bool WorkspaceController::workspaceVisible() const { return m_visible; }
bool WorkspaceController::projectAvailable() const { return m_available; }
QString WorkspaceController::documentText() const { return m_documentText; }
qreal WorkspaceController::treeScroll() const { return m_treeScroll; }
qreal WorkspaceController::documentScroll() const { return m_documentScroll; }
bool WorkspaceController::busy() const { return m_busy; }
QString WorkspaceController::error() const { return m_error; }

QUrl WorkspaceController::projectFolder() const
{
    for (const auto &project : m_projects) {
        if (project.id == m_activeId)
            return QUrl::fromLocalFile(project.root);
    }
    return {};
}

QString WorkspaceController::projectName() const
{
    for (const auto &project : m_projects) {
        if (project.id == m_activeId)
            return project.name;
    }
    return {};
}

QString WorkspaceController::documentPath() const
{
    return QDir::toNativeSeparators(m_document);
}

QString WorkspaceController::openEntry() const
{
    return m_activeId.isEmpty() ? QString() : m_document;
}

bool WorkspaceController::restoreLastProject() const
{
    return m_settings.value(QStringLiteral("restoreLastProject"), false).toBool();
}

void WorkspaceController::setRestoreLastProject(bool enabled)
{
    if (enabled == restoreLastProject())
        return;
    m_settings.setValue(QStringLiteral("restoreLastProject"), enabled);
    emit restoreLastProjectChanged();
}

void WorkspaceController::start()
{
    if (restoreLastProject()) {
        const QString id = m_settings.value(QStringLiteral("lastProject")).toString();
        if (findProject(id))
            openProject(id);
    }
}

void WorkspaceController::showProjects()
{
    if (m_busy || (dirty() && protectDraft([this] { showProjects(); })))
        return;
    saveSession();
    m_visible = false;
    clearError();
    emit workspaceChanged();
    emit projectsChanged();
}

void WorkspaceController::openFolder(const QUrl &folder)
{
    registerFolder(folder, {}, false);
}

void WorkspaceController::createProject(const QUrl &folder, const QString &name)
{
    registerFolder(folder, name, true);
}

void WorkspaceController::registerFolder(const QUrl &folder, const QString &name, bool create)
{
    if (m_busy || (dirty() && protectDraft([this, folder, name, create] { registerFolder(folder, name, create); })))
        return;
    const QString path = folder.toLocalFile();
    runCommand([path, name, create] { return projectDirectory(path, name, create); },
               [this](const QString &root) {
        for (auto &project : m_projects) {
            if (samePath(project.root, root)) {
                activateProject(project);
                return;
            }
        }

        QString name = QFileInfo(root).fileName();
        if (name.isEmpty())
            name = QDir::toNativeSeparators(root);
        m_projects.append({QUuid::createUuid().toString(QUuid::WithoutBraces), root, name,
                           {}, {}, {}, 0, 0});
        activateProject(m_projects.last());
    });
}

void WorkspaceController::openProject(const QString &id)
{
    const Project *project = findProject(id);
    if (!project || m_busy || (dirty() && protectDraft([this, id] { openProject(id); })))
        return;

    const QString root = project->root;
    runCommand([root] {
        return projectExists(root)
            ? Result{root, {}}
            : Result{{}, tr("The project folder is unavailable. Use Locate folder to relink it.")};
    }, [this, id](const QString &) {
        if (auto *project = findProject(id))
            activateProject(*project);
    });
}

void WorkspaceController::relinkProject(const QString &id, const QUrl &folder)
{
    if (m_busy || (dirty() && protectDraft([this, id, folder] { relinkProject(id, folder); })))
        return;
    const QString path = folder.toLocalFile();
    runCommand([path] { return projectDirectory(path, {}, false); },
               [this, id](const QString &root) {
        auto *project = findProject(id);
        if (!project)
            return;
        for (const auto &other : m_projects) {
            if (other.id != id && samePath(other.root, root)) {
                setError(tr("This folder is already registered as another project."));
                return;
            }
        }
        project->root = root;
        activateProject(*project);
    });
}

void WorkspaceController::renameProject(const QString &id, const QString &name)
{
    auto *project = findProject(id);
    if (!project || m_busy)
        return;
    const QString displayName = name.trimmed();
    if (displayName.isEmpty()) {
        setError(tr("Enter a project name."));
        return;
    }
    project->name = displayName;
    writeProject(*project);
    emit projectsChanged();
    if (id == m_activeId)
        emit workspaceChanged();
}

void WorkspaceController::revealProject(const QString &id)
{
    const auto *project = findProject(id);
    if (project && (!projectExists(project->root)
                    || !QDesktopServices::openUrl(QUrl::fromLocalFile(project->root))))
        setError(tr("Could not open the project folder in the file manager."));
}

void WorkspaceController::removeProject(const QString &id)
{
    if (m_busy || !findProject(id))
        return;
    if (id == m_activeId && dirty() && protectDraft([this, id] { removeProject(id); }))
        return;
    if (id == m_activeId) {
        resetWorkspace();
        m_visible = false;
        emit workspaceChanged();
        emit documentChanged();
    }
    if (m_settings.value(QStringLiteral("lastProject")).toString() == id)
        m_settings.remove(QStringLiteral("lastProject"));
    m_settings.remove(QStringLiteral("projects/") + id);
    m_projects.removeIf([&id](const Project &project) { return project.id == id; });
    emit projectsChanged();
}

void WorkspaceController::openFile(const QUrl &file, const QString &anchor)
{
    if (m_busy || (dirty() && protectDraft([this, file, anchor] { openFile(file, anchor); })))
        return;
    clearError();
    setBusy(true);
    auto *watcher = new QFutureWatcher<DocumentFile::Loaded>(this);
    connect(watcher, &QFutureWatcher<DocumentFile::Loaded>::finished, this, [this, watcher, anchor] {
        const auto result = watcher->result();
        watcher->deleteLater();
        if (result.error.isEmpty()) {
            saveSession();
            resetWorkspace();
            setDocumentContent(result);
            m_visible = true;
            updateWatches({});
            emit workspaceChanged();
            emit documentScrollRestored();
            if (!anchor.isEmpty())
                emit headingRequested(anchor);
        } else {
            setError(result.error);
        }
        setBusy(false);
    });
    const QString path = file.toLocalFile();
    watcher->setFuture(QtConcurrent::run([path] { return DocumentFile::load({}, path, true); }));
}

void WorkspaceController::openEntryFile(const QString &path, const QString &anchor)
{
    if (m_busy || m_activeId.isEmpty() || !markdownPath(path))
        return;
    if (path == m_document) {
        if (!anchor.isEmpty())
            emit headingRequested(anchor);
        return;
    }
    if (dirty() && protectDraft([this, path, anchor] { openEntryFile(path, anchor); }))
        return;
    loadEntry(path, true, anchor);
}

void WorkspaceController::storeScroll(qreal treePosition, qreal documentPosition)
{
    m_treeScroll = std::isfinite(treePosition) ? std::max(qreal(0), treePosition) : 0;
    m_documentScroll = std::isfinite(documentPosition) ? std::max(qreal(0), documentPosition) : 0;
}

void WorkspaceController::saveSession()
{
    if (auto *project = activeProject()) {
        project->document = m_document.isEmpty() ? m_requestedDocument : m_document;
        project->expanded = m_tree.expandedPaths();
        project->treeScroll = m_treeScroll;
        project->documentScroll = m_documentScroll;
        writeProject(*project);
    }
}

void WorkspaceController::refresh()
{
    if (m_activeId.isEmpty())
        reloadDocument();
    else {
        runScan();
        reloadDocument();
    }
    if (!m_visible)
        emit projectsChanged();
    emit searchFilesChanged();
}

void WorkspaceController::clearError()
{
    setError({});
}

void WorkspaceController::createEntry(const QString &parent, const QString &name, bool directory)
{
    const QString root = projectFolder().toLocalFile();
    if (root.isEmpty() || m_busy)
        return;
    if (!directory && dirty() && protectDraft([this, parent, name] { createEntry(parent, name, false); }))
        return;
    runCommand([root, parent, name, directory] {
        return WorkspaceFiles::createEntry(root, parent, name, directory);
    }, [this, root, parent, directory](const QString &created) {
        if (!parent.isEmpty())
            m_tree.setExpanded(parent, true);
        runScan();
        if (!directory) {
            QMetaObject::invokeMethod(this, [this, root, created] {
                if (!m_busy && projectFolder().toLocalFile() == root) {
                    emit newDocumentRequested(created);
                    openEntryFile(created);
                }
            }, Qt::QueuedConnection);
        }
    });
}

void WorkspaceController::renameEntry(const QString &path, const QString &name)
{
    const QString parent = path.contains(u'/') ? path.section(u'/', 0, -2) : QString();
    relocateEntry(path, parent, name);
}

void WorkspaceController::moveEntry(const QString &path, const QUrl &folder)
{
    const QString root = projectFolder().toLocalFile();
    if (root.isEmpty())
        return;

    const QString selected = folder.toLocalFile();
    const QString parent = relativePath(root, selected);
    if (selected.isEmpty() || parent.isNull()) {
        setError(tr("Choose a destination inside the current project."));
        return;
    }
    relocateEntry(path, parent, path.section(u'/', -1));
}

void WorkspaceController::relocateEntry(const QString &path, const QString &parent, const QString &name)
{
    const QString root = projectFolder().toLocalFile();
    if (root.isEmpty() || m_busy)
        return;
    if (dirty() && rebasePath(m_document, path, {}).isEmpty()
        && protectDraft([this, path, parent, name] { relocateEntry(path, parent, name); }))
        return;
    runCommand([root, path, parent, name] { return relocate(root, path, parent, name); },
               [this, path, parent](const QString &destination) {
        ++m_workspaceVersion;
        m_pendingDocument.clear();
        m_reloadPending = false;
        QStringList expanded = m_tree.expandedPaths();
        for (QString &item : expanded)
            item = rebasePath(item, path, destination);
        if (!parent.isEmpty())
            expanded.append(parent);
        m_tree.setExpandedPaths(expanded);
        const QString updated = rebasePath(m_document, path, destination);
        if (updated != m_document) {
            m_document = updated;
            emit documentChanged();
        }
        saveSession();
        runScan();
        if (!m_document.isEmpty())
            loadEntry(m_document, false);
    });
}

void WorkspaceController::deleteEntry(const QString &path, bool permanent)
{
    const QString root = projectFolder().toLocalFile();
    if (root.isEmpty() || m_busy)
        return;
    if (dirty() && rebasePath(m_document, path, {}).isEmpty()
        && protectDraft([this, path, permanent] { deleteEntry(path, permanent); }))
        return;
    runCommand([root, path, permanent] { return removeEntry(root, path, permanent); },
               [this, path](const QString &) {
        ++m_workspaceVersion;
        m_pendingDocument.clear();
        m_reloadPending = false;
        QStringList expanded = m_tree.expandedPaths();
        expanded.removeIf([&path](const QString &item) { return rebasePath(item, path, {}).isEmpty(); });
        m_tree.setExpandedPaths(expanded);
        if (!m_document.isEmpty() && rebasePath(m_document, path, {}).isEmpty())
            clearDocument();
        saveSession();
        runScan();
        updateWatches(m_directories);
    });
}

QString WorkspaceController::rebasePath(const QString &path, const QString &from, const QString &to)
{
    if (path.isEmpty())
        return path;
    if (samePath(path, from))
        return to;
    if (path.size() > from.size() && path.at(from.size()) == u'/'
        && samePath(path.left(from.size()), from))
        return to.isEmpty() ? QString() : to + path.sliced(from.size());
    return path;
}

void WorkspaceController::runCommand(std::function<Result()> action,
                                     std::function<void(const QString &)> finished)
{
    if (m_busy)
        return;
    clearError();
    setBusy(true);
    auto *watcher = new QFutureWatcher<Result>(this);
    connect(watcher, &QFutureWatcher<Result>::finished, this,
            [this, watcher, finished = std::move(finished)] {
        const Result result = watcher->result();
        watcher->deleteLater();
        if (result.error.isEmpty()) {
            finished(result.path);
        } else {
            setError(result.error);
            if (!m_activeId.isEmpty())
                runScan();
        }
        setBusy(false);
    });
    watcher->setFuture(QtConcurrent::run(std::move(action)));
}

WorkspaceController::Project *WorkspaceController::findProject(const QString &id)
{
    const auto found = std::find_if(m_projects.begin(), m_projects.end(),
                                   [&id](const Project &project) { return project.id == id; });
    return found == m_projects.end() ? nullptr : &*found;
}

WorkspaceController::Project *WorkspaceController::activeProject()
{
    return findProject(m_activeId);
}

void WorkspaceController::writeProject(const Project &project)
{
    m_settings.beginGroup(QStringLiteral("projects/") + project.id);
    m_settings.setValue(QStringLiteral("root"), project.root);
    m_settings.setValue(QStringLiteral("name"), project.name);
    m_settings.setValue(QStringLiteral("lastOpened"), project.lastOpened);
    m_settings.setValue(QStringLiteral("document"), project.document);
    m_settings.setValue(QStringLiteral("expanded"), project.expanded);
    m_settings.setValue(QStringLiteral("treeScroll"), project.treeScroll);
    m_settings.setValue(QStringLiteral("documentScroll"), project.documentScroll);
    m_settings.endGroup();
}

void WorkspaceController::activateProject(Project &project)
{
    saveSession();
    resetWorkspace();
    m_activeId = project.id;
    m_available = true;
    m_visible = true;
    m_tree.setExpandedPaths(project.expanded);
    m_treeScroll = project.treeScroll;
    m_documentScroll = project.documentScroll;
    m_document = project.document;
    m_restoreTree = true;
    m_restoreDocument = !m_document.isEmpty();
    project.lastOpened = QDateTime::currentDateTimeUtc();
    m_settings.setValue(QStringLiteral("lastProject"), project.id);
    writeProject(project);
    emit workspaceChanged();
    emit projectAvailableChanged();
    emit documentChanged();
    emit projectsChanged();
    updateWatches({project.root});
    runScan();
    if (!project.document.isEmpty())
        loadEntry(project.document, false);
}

void WorkspaceController::resetWorkspace()
{
    ++m_workspaceVersion;
    m_activeId.clear();
    m_available = false;
    clearDocument();
    m_requestedDocument.clear();
    m_requestedAnchor.clear();
    m_pendingDocument.clear();
    m_pendingAnchor.clear();
    m_treeScroll = 0;
    m_documentScroll = 0;
    m_restoreTree = false;
    m_restoreDocument = false;
    m_reloadPending = false;
    m_tree.setEntries({});
    m_tree.setExpandedPaths({});
    updateWatches({});
    emit projectAvailableChanged();
}

void WorkspaceController::setBusy(bool busy)
{
    if (m_busy != busy) {
        m_busy = busy;
        emit busyChanged();
    }
}

void WorkspaceController::setError(const QString &error)
{
    if (m_error != error) {
        m_error = error;
        emit errorChanged();
    }
}

void WorkspaceController::loadEntry(const QString &path, bool manual, const QString &anchor)
{
    if (manual) {
        clearError();
        setBusy(true);
    }
    if (m_loading) {
        if (manual || !m_pendingManual || m_pendingDocument.isEmpty()) {
            m_pendingDocument = path;
            m_pendingAnchor = anchor;
            m_pendingManual = manual;
        }
        return;
    }
    const QString root = projectFolder().toLocalFile();
    m_loadVersion = m_workspaceVersion;
    m_loading = true;
    m_manualDocumentLoad = manual;
    m_requestedDocument = path;
    m_requestedAnchor = anchor;
    m_documentLoad.setFuture(QtConcurrent::run([root, path] { return DocumentFile::load(root, path); }));
}

void WorkspaceController::reloadDocument()
{
    if (m_document.isEmpty())
        return;
    if (m_loading)
        m_reloadPending = true;
    else if (!m_busy)
        loadEntry(m_document, false);
}

void WorkspaceController::runScan()
{
    const QString root = projectFolder().toLocalFile();
    if (root.isEmpty())
        return;
    if (m_scanning) {
        m_scanPending = true;
        return;
    }
    m_scanVersion = m_workspaceVersion;
    m_scanning = true;
    m_scan.setFuture(QtConcurrent::run([root] { return scan(root); }));
}

void WorkspaceController::finishScan()
{
    m_scanning = false;
    if (m_scanVersion == m_workspaceVersion) {
        auto snapshot = m_scan.result();
        if (m_available != snapshot.available) {
            m_available = snapshot.available;
            emit projectAvailableChanged();
            emit projectsChanged();
        }
        m_tree.setEntries(std::move(snapshot.entries));
        updateWatches(snapshot.directories);
        if (std::exchange(m_restoreTree, false))
            emit treeRestored();
    }
    if (std::exchange(m_scanPending, false))
        runScan();
}

void WorkspaceController::updateWatches(const QStringList &directories)
{
    m_directories = directories;
    QSet<QString> wantedDirectories(directories.begin(), directories.end());
    const QString root = projectFolder().toLocalFile();
    if (!root.isEmpty())
        wantedDirectories.insert(QFileInfo(root).absolutePath());

    const QString file = m_document.isEmpty() ? QString()
        : root.isEmpty() ? m_document : QDir(root).filePath(m_document);
    if (!file.isEmpty())
        wantedDirectories.insert(QFileInfo(file).absolutePath());

    const auto oldDirectories = m_files.directories();
    const QSet<QString> watched(oldDirectories.begin(), oldDirectories.end());
    const auto oldFiles = m_files.files();
    QStringList remove = (watched - wantedDirectories).values();
    for (const QString &old : oldFiles) {
        if (old != file)
            remove.append(old);
    }
    if (!remove.isEmpty())
        m_files.removePaths(remove);

    QStringList add = (wantedDirectories - watched).values();
    if (!file.isEmpty() && !oldFiles.contains(file))
        add.append(file);
    const bool incomplete = !add.isEmpty() && !m_files.addPaths(add).isEmpty();
    if ((incomplete || (!root.isEmpty() && !m_available)) && !m_watchFallback.isActive())
        m_watchFallback.start();
    else if (!incomplete && (root.isEmpty() || m_available))
        m_watchFallback.stop();
}
