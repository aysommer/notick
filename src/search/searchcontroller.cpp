#include "searchcontroller.h"

#include "filesystem.h"

#include <QCoreApplication>
#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <utility>

SearchController::SearchController(QObject *parent) : QObject(parent)
{
    m_debounce.setInterval(180);
    m_debounce.setSingleShot(true);
    connect(&m_debounce, &QTimer::timeout, this, &SearchController::dispatch);
    m_poll.setInterval(15000);
    connect(&m_poll, &QTimer::timeout, this, &SearchController::refresh);
}

SearchController::~SearchController() { stop(); }

QVariantList SearchController::results() const { return m_results; }
QString SearchController::status() const { return m_status; }
QString SearchController::error() const { return m_error; }
bool SearchController::indexing() const { return (!m_ready && !m_startFailed && m_process) || m_command == QStringLiteral("index"); }
bool SearchController::searching() const { return m_needsQuery || m_command == QStringLiteral("query"); }

void SearchController::setProject(const QString &id, const QUrl &root)
{
    const QString path = root.toLocalFile();
    if (m_id == id && m_root == path)
        return;
    stop();
    m_id = id;
    m_root = path;
    m_query.clear();
    m_results.clear();
    m_error.clear();
    m_status.clear();
    m_dictionary.clear();
    m_needsQuery = false;
    m_force = false;
    m_clear = false;
    m_cleared = false;
    if (!m_root.isEmpty() && !m_id.isEmpty())
        start();
    emit changed();
}

void SearchController::setQuery(const QString &query)
{
    const QString text = query.simplified();
    if (text == m_query)
        return;
    m_query = text;
    ++m_queryId;
    m_results.clear();
    m_needsQuery = !m_query.isEmpty() && !m_cleared;
    m_debounce.start();
    emit changed();
}

void SearchController::refresh()
{
    if (!m_process || m_root.isEmpty() || m_cleared)
        return;
    m_results.removeIf([this](const QVariant &hit) {
        return WorkspaceFiles::resolve(m_root, hit.toMap().value(QStringLiteral("path")).toString()).isEmpty();
    });
    m_needsIndex = true;
    m_debounce.start();
    emit changed();
}

void SearchController::retry()
{
    if (m_root.isEmpty())
        return;
    stop();
    m_error.clear();
    m_cleared = false;
    m_needsQuery = !m_query.isEmpty();
    start();
}

void SearchController::rebuild()
{
    if (!m_ready) {
        retry();
        return;
    }
    m_cleared = false;
    m_force = true;
    refresh();
}

void SearchController::clear()
{
    if (!m_ready)
        return;
    m_clear = true;
    m_cleared = true;
    m_needsIndex = false;
    m_needsQuery = false;
    m_results.clear();
    ++m_queryId;
    dispatch();
    emit changed();
}

void SearchController::importDictionary(const QUrl &file)
{
    if (!m_ready)
        return;
    m_dictionary = file.toLocalFile();
    dispatch();
}

void SearchController::start()
{
    m_startFailed = false;
    m_needsIndex = true;
    m_status = tr("Starting local search…");
    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::SeparateChannels);
    m_process->setStandardErrorFile(QProcess::nullDevice());
    connect(m_process, &QProcess::readyReadStandardOutput, this, &SearchController::readMessages);
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        fail(tr("Could not start the local search process."));
    });
    connect(m_process, &QProcess::finished, this, [this](int, QProcess::ExitStatus) {
        if (m_error.isEmpty())
            fail(tr("The local search process stopped. Try again."));
    });
    const auto assets = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("search-model"));
    const auto profile = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    const auto data = QDir(profile).filePath(QStringLiteral("search/") + m_id);
    m_process->start(QCoreApplication::applicationFilePath(),
                     {QStringLiteral("--search-worker"), assets, m_root, data});
    m_poll.start();
    emit changed();
}

void SearchController::stop()
{
    m_debounce.stop();
    m_poll.stop();
    if (auto *process = std::exchange(m_process, nullptr)) {
        disconnect(process, nullptr, this, nullptr);
        if (process->state() != QProcess::NotRunning) {
            process->kill();
            process->waitForFinished(500);
        }
        delete process;
    }
    m_pending.clear();
    m_command.clear();
    m_ready = false;
}

void SearchController::dispatch()
{
    if (!m_ready || !m_process || !m_command.isEmpty())
        return;

    QJsonObject request;
    if (std::exchange(m_clear, false)) {
        m_command = QStringLiteral("clear");
    } else if (!m_dictionary.isEmpty()) {
        m_command = QStringLiteral("dictionary");
        request.insert(QStringLiteral("path"), std::exchange(m_dictionary, {}));
    } else if (std::exchange(m_needsIndex, false) && !m_cleared) {
        m_command = QStringLiteral("index");
        m_status = tr("Updating the search index…");
        request.insert(QStringLiteral("rebuild"), std::exchange(m_force, false));
    } else if (std::exchange(m_needsQuery, false) && !m_query.isEmpty() && !m_cleared) {
        m_command = QStringLiteral("query");
        request.insert(QStringLiteral("id"), m_queryId);
        request.insert(QStringLiteral("text"), m_query);
    } else {
        return;
    }
    request.insert(QStringLiteral("command"), m_command);
    m_error.clear();
    m_process->write(QJsonDocument(request).toJson(QJsonDocument::Compact) + '\n');
    emit changed();
}

void SearchController::readMessages()
{
    m_pending += m_process->readAllStandardOutput();
    qsizetype ending;
    while ((ending = m_pending.indexOf('\n')) >= 0) {
        const auto message = QJsonDocument::fromJson(m_pending.left(ending)).object();
        m_pending.remove(0, ending + 1);
        const auto event = message.value(QStringLiteral("event")).toString();
        if (event == QStringLiteral("progress")) {
            m_status = tr("Indexing %1 of %2 notes").arg(message.value(QStringLiteral("done")).toInt())
                           .arg(message.value(QStringLiteral("total")).toInt());
            const int skipped = message.value(QStringLiteral("skipped")).toInt();
            if (skipped)
                m_status += tr(" · %1 skipped").arg(skipped);
            emit changed();
            continue;
        }
        m_command.clear();
        if (event == QStringLiteral("ready")) {
            m_ready = true;
        } else if (event == QStringLiteral("indexed")) {
            const int skipped = message.value(QStringLiteral("skipped")).toInt();
            m_status = skipped ? tr("Index ready · %1 notes skipped").arg(skipped) : tr("Index ready");
            m_needsQuery = !m_query.isEmpty() && !m_cleared;
        } else if (event == QStringLiteral("cleared")) {
            m_status = tr("Index cleared. Rebuild it to resume search.");
        } else if (event == QStringLiteral("dictionary")) {
            m_status = tr("Search dictionary imported");
            m_needsQuery = !m_query.isEmpty() && !m_cleared;
        } else if (event == QStringLiteral("results")) {
            if (message.value(QStringLiteral("id")).toInt() == m_queryId && !m_cleared)
                m_results = message.value(QStringLiteral("items")).toArray().toVariantList();
        } else if (event == QStringLiteral("error")) {
            const auto responseId = message.value(QStringLiteral("id"));
            if (responseId.isNull() || responseId.isUndefined() || responseId.toInt() == m_queryId)
                fail(message.value(QStringLiteral("message")).toString());
            else
                dispatch();
            continue;
        }
        emit changed();
        dispatch();
    }
}

void SearchController::fail(const QString &message)
{
    m_error = message;
    m_status.clear();
    m_command.clear();
    m_needsQuery = false;
    m_startFailed = !m_ready;
    emit changed();
}
