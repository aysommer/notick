#include "workspacecontroller.h"

#include "markdown.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QtConcurrentRun>
#include <utility>

QUrl WorkspaceController::documentUrl() const
{
    if (m_document.isEmpty())
        return {};
    return QUrl::fromLocalFile(m_activeId.isEmpty() ? m_document
                            : QDir(projectFolder().toLocalFile()).filePath(m_document));
}

bool WorkspaceController::editable() const
{
    return m_original.state == DocumentFile::Revision::Present;
}

bool WorkspaceController::dirty() const
{
    return editable() && m_draftRaw != m_originalRaw;
}

bool WorkspaceController::diskChanged() const { return m_diskChanged; }

QString WorkspaceController::conflictMessage() const
{
    if (conflictMissing())
        return tr("The original file was moved or deleted. Restore it at its original path or save the draft as a copy.");
    if (!canOverwriteConflict())
        return tr("The current file cannot be safely read or replaced. Save a copy to keep your draft.");
    return tr("The file changed on disk after it was opened. Choose which version to keep.");
}

bool WorkspaceController::canReloadConflict() const
{
    return m_conflict.state == DocumentFile::Revision::Present
        && !DocumentFile::decode(m_conflict).isNull();
}

bool WorkspaceController::canOverwriteConflict() const
{
    return conflictMissing() || canReloadConflict();
}

bool WorkspaceController::conflictMissing() const
{
    return m_conflict.state == DocumentFile::Revision::Missing;
}

void WorkspaceController::followLink(const QString &target)
{
    if (m_busy || !editable())
        return;
    const QUrl link = Markdown::linkUrl(target);
    if (link.isEmpty())
        return;
    if (!link.isRelative()) {
        if (!QDesktopServices::openUrl(link))
            setError(tr("Could not open the link."));
        return;
    }

    const QString anchor = link.fragment(QUrl::FullyDecoded);
    if (link.path().isEmpty()) {
        if (!anchor.isEmpty())
            emit headingRequested(anchor);
        return;
    }

    const QString file = Markdown::localReference(link, documentUrl(), projectFolder());
    if (file.isEmpty()) {
        setError(tr("The link points to a file outside the permitted folder or to a missing file."));
        return;
    }
    if (WorkspaceFiles::samePath(file, documentUrl().toLocalFile())) {
        if (!anchor.isEmpty())
            emit headingRequested(anchor);
    } else if (WorkspaceFiles::markdownPath(file)) {
        if (m_activeId.isEmpty())
            openFile(QUrl::fromLocalFile(file), anchor);
        else
            openEntryFile(WorkspaceFiles::relativePath(projectFolder().toLocalFile(), file), anchor);
    } else if (!Markdown::viewableAttachment(file)) {
        setError(tr("This attachment type cannot be opened from a note."));
    } else if (!QDesktopServices::openUrl(QUrl::fromLocalFile(file))) {
        setError(tr("Could not open the attachment."));
    }
}

void WorkspaceController::editDocument(const QString &text)
{
    if (m_busy || !editable() || text == m_documentText)
        return;
    if (text == DocumentFile::normalized(m_originalRaw))
        m_draftRaw = m_originalRaw;
    else
        m_draftRaw = DocumentFile::applyEdit(m_draftRaw, m_documentText, text);
    m_documentText = text;
    emit draftChanged();
}

void WorkspaceController::saveDocument()
{
    if (m_busy)
        return;
    if (!dirty()) {
        continueAfterDraft();
        return;
    }
    commitDraft(m_original);
}

void WorkspaceController::closeDocument()
{
    if (m_busy || m_document.isEmpty()
        || (dirty() && protectDraft([this] { closeDocument(); })))
        return;

    m_loadVersion = -1;
    m_pendingDocument.clear();
    m_pendingAnchor.clear();
    m_reloadPending = false;
    clearDocument();
    updateWatches(m_directories);
    if (m_activeId.isEmpty())
        showProjects();
    else
        saveSession();
}

void WorkspaceController::requestClose()
{
    if (!m_busy)
        protectDraft([this] { emit closeApproved(); });
}

void WorkspaceController::chooseDraft(const QString &choice)
{
    if (m_busy)
        return;
    if (choice == QStringLiteral("save")) {
        saveDocument();
    } else if (choice == QStringLiteral("discard")) {
        setDocumentContent({m_document, m_originalRaw, m_original, {}});
        continueAfterDraft();
        reloadDocument();
    } else {
        m_afterDraft = {};
    }
}

void WorkspaceController::resolveConflict(const QString &choice)
{
    if (m_busy)
        return;
    if (choice == QStringLiteral("overwrite") && canOverwriteConflict()) {
        commitDraft(m_conflict);
    } else if (choice == QStringLiteral("reload") && canReloadConflict()) {
        const auto revision = m_conflict;
        setDocumentContent({m_document, DocumentFile::decode(revision), revision, {}});
        continueAfterDraft();
        reloadDocument();
    } else {
        m_afterDraft = {};
    }
}

void WorkspaceController::saveCopy(const QUrl &file)
{
    if (m_busy || !editable())
        return;
    const QString path = file.toLocalFile();
    const QByteArray bytes = DocumentFile::encode(m_draftRaw, m_original);
    clearError();
    setBusy(true);
    auto *watcher = new QFutureWatcher<QString>(this);
    connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher] {
        const QString error = watcher->result();
        watcher->deleteLater();
        setBusy(false);
        if (!error.isEmpty()) {
            setError(error);
            m_afterDraft = {};
        } else if (m_afterDraft) {
            setDocumentContent({m_document, m_originalRaw, m_original, {}});
            continueAfterDraft();
        }
    });
    watcher->setFuture(QtConcurrent::run([path, bytes] { return DocumentFile::saveCopy(path, bytes); }));
}

void WorkspaceController::setDocumentContent(const DocumentFile::Loaded &document)
{
    m_document = document.path;
    m_originalRaw = document.raw;
    m_draftRaw = document.raw;
    m_original = document.revision;
    m_documentText = DocumentFile::normalized(document.raw);
    setDiskChanged(false);
    emit documentChanged();
    emit draftChanged();
    emit sourceReset();
}

void WorkspaceController::clearDocument()
{
    m_documentScroll = 0;
    m_restoreDocument = false;
    setDocumentContent({});
}

void WorkspaceController::setDiskChanged(bool changed)
{
    if (m_diskChanged != changed) {
        m_diskChanged = changed;
        emit diskChangedChanged();
    }
}

bool WorkspaceController::protectDraft(std::function<void()> resume)
{
    if (!dirty()) {
        resume();
        return false;
    }
    if (!m_afterDraft) {
        m_afterDraft = std::move(resume);
        emit draftDecisionRequested();
    }
    return true;
}

void WorkspaceController::continueAfterDraft()
{
    const auto resume = std::exchange(m_afterDraft, {});
    if (resume)
        resume();
}

void WorkspaceController::commitDraft(const DocumentFile::Revision &expected)
{
    const QString path = m_document;
    const QString root = projectFolder().toLocalFile();
    const QByteArray bytes = DocumentFile::encode(m_draftRaw, m_original);

    clearError();
    m_loadVersion = -1;
    setBusy(true);
    auto *watcher = new QFutureWatcher<DocumentFile::Saved>(this);
    connect(watcher, &QFutureWatcher<DocumentFile::Saved>::finished, this, [this, watcher] {
        const auto result = watcher->result();
        watcher->deleteLater();
        setBusy(false);
        if (result.conflict) {
            m_conflict = result.revision;
            setDiskChanged(true);
            emit conflictChanged();
            emit conflictRequested();
        } else if (!result.error.isEmpty()) {
            m_afterDraft = {};
            setError(result.error);
        } else {
            m_original = result.revision;
            m_originalRaw = m_draftRaw;
            setDiskChanged(false);
            updateWatches(m_directories);
            emit draftChanged();
            continueAfterDraft();
        }
    });
    watcher->setFuture(QtConcurrent::run([root, path, expected, bytes] {
        return DocumentFile::save(root, path, expected, bytes);
    }));
}
