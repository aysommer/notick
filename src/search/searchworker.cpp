#include "searchworker.h"

#include "documentfile.h"
#include "embedding.h"
#include "filesystem.h"
#include "markdown.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSet>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <algorithm>
#include <cstring>
#include <iostream>
#include <stdexcept>

namespace {

/**
 * Writes a protocol response, and never prints input text to diagnostic logs.
 */
void reply(const QJsonObject &message)
{
    const QByteArray output = QJsonDocument(message).toJson(QJsonDocument::Compact);
    std::cout.write(output.constData(), output.size()) << '\n' << std::flush;
}

/**
 * Executes a prepared SQLite operation and reports an error without its data.
 */
void execute(QSqlQuery &query)
{
    if (!query.exec())
        throw std::runtime_error("The project search index could not be updated.");
}

void statement(QSqlDatabase &database, const QString &sql)
{
    QSqlQuery query(database);
    if (!query.exec(sql))
        throw std::runtime_error("The project search index could not be updated.");
}

/**
 * Builds a whole-identifier match independent of the model's tokenization.
 */
QRegularExpression identifierPattern(const QString &query)
{
    static const QRegularExpression identifier(
        QStringLiteral(R"(^(?=[\p{L}\p{N}_.-]*\p{N})[\p{L}\p{N}]+(?:[._-][\p{L}\p{N}]+)*$)"));
    if (!identifier.match(query).hasMatch())
        return {};
    return QRegularExpression(QStringLiteral(R"((?<![\p{L}\p{N}_.-])%1(?![\p{L}\p{N}_-]|\.[\p{L}\p{N}]))")
                                   .arg(QRegularExpression::escape(query)),
                              QRegularExpression::CaseInsensitiveOption);
}

/**
 * Highlights literal matches in an escaped, bounded result excerpt.
 */
QString excerpt(const QString &text, const QString &query, const QRegularExpression &identifier, bool exact)
{
    const auto pattern = exact && !identifier.pattern().isEmpty() ? identifier
        : QRegularExpression(QRegularExpression::escape(query), QRegularExpression::CaseInsensitiveOption);
    const auto match = pattern.match(text);
    qsizetype start = match.hasMatch() ? qMax(qsizetype(0), match.capturedStart() - 70) : 0;
    if (start > 0 && text[start].isLowSurrogate())
        --start;
    qsizetype end = qMin(start + 300, text.size());
    if (end < text.size() && text[end].isLowSurrogate())
        --end;
    const auto sample = text.sliced(start, end - start);
    QString html = start > 0 ? QStringLiteral("…") : QString();
    qsizetype position = 0;
    for (const auto &hit : pattern.globalMatch(sample)) {
        html += sample.sliced(position, hit.capturedStart() - position).toHtmlEscaped();
        html += QStringLiteral("<b>") + hit.captured().toHtmlEscaped() + QStringLiteral("</b>");
        position = hit.capturedEnd();
    }
    html += sample.sliced(position).toHtmlEscaped();
    if (end < text.size())
        html += QStringLiteral("…");
    return html;
}

/**
 * Minimum cosine similarity between a query and a stored chunk for a semantic hit.
 * E5 embeddings are L2-normalized, so the dot product equals the cosine; 0.70 is
 * the empirical cutoff where unrelated prose starts to score for this model.
 * Raise it to narrow results, lower it to widen recall.
 */
constexpr float kMinimumSemanticSimilarity = 0.70F;

/**
 * One indexed chunk kept in the in-memory query cache.
 */
struct CachedChunk
{
    QString path;
    QString title;
    QString heading;
    QString anchor;
    QString snippet;
    qsizetype offset; // index of the chunk's first float in Index::m_cacheData
};

/**
 * Owns one project's stored embeddings and the local synonym dictionary.
 */
class Index
{
public:
    Index(const QString &assets, const QString &root, const QString &data)
        : model(assets), projectRoot(root), dictionaryFile(QDir(data).filePath(QStringLiteral("dictionary.json")))
    {
        if (!QDir().mkpath(data))
            throw std::runtime_error("The project search data folder could not be created.");
        database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"));
        database.setConnectOptions(QStringLiteral("QSQLITE_BUSY_TIMEOUT=5000"));
        database.setDatabaseName(QDir(data).filePath(QStringLiteral("index.sqlite")));
        if (!database.open())
            throw std::runtime_error("The project search database could not be opened.");
        statement(database, QStringLiteral("PRAGMA foreign_keys = ON"));
        statement(database, QStringLiteral("CREATE TABLE IF NOT EXISTS notes (path TEXT PRIMARY KEY, revision TEXT NOT NULL, title TEXT NOT NULL)"));
        // Guards against duplicate version rows if two worker processes ever share a database.
        statement(database, QStringLiteral("CREATE TABLE IF NOT EXISTS chunks (path TEXT NOT NULL REFERENCES notes ON DELETE CASCADE, heading TEXT NOT NULL, anchor TEXT NOT NULL, snippet TEXT NOT NULL, vector BLOB NOT NULL)"));
        statement(database, QStringLiteral("CREATE INDEX IF NOT EXISTS chunk_paths ON chunks(path)"));
        statement(database, QStringLiteral("CREATE TABLE IF NOT EXISTS metadata (version TEXT NOT NULL)"));

        QFile file(dictionaryFile);
        if (file.open(QIODevice::ReadOnly))
            dictionary = QJsonDocument::fromJson(file.readAll()).object();
    }

    /**
     * Reuses unchanged notes and publishes a complete pass in one transaction.
     */
    void scan(bool rebuild)
    {
        const auto snapshot = WorkspaceFiles::scan(projectRoot);
        if (!snapshot.available)
            throw std::runtime_error("The project folder is unavailable.");

        const QString version = QStringLiteral("2:") + model.fingerprint();
        QSqlQuery versionQuery(database);
        if (!versionQuery.exec(QStringLiteral("SELECT version FROM metadata")) || !versionQuery.next()
            || versionQuery.value(0).toString() != version)
            rebuild = true;
        versionQuery.finish();
        if (!database.transaction())
            throw std::runtime_error("Could not start the index update.");

        try {
            if (rebuild)
                statement(database, QStringLiteral("DELETE FROM notes"));
            QSet<QString> seen;
            int total = 0;
            int done = 0;
            int skipped = 0;
            for (const auto &entry : snapshot.entries)
                total += !entry.directory;

            QSqlQuery remove(database);
            remove.prepare(QStringLiteral("DELETE FROM notes WHERE path=?"));
            QSqlQuery revisionQuery(database);
            revisionQuery.prepare(QStringLiteral("SELECT revision FROM notes WHERE path=?"));
            QSqlQuery insertNote(database);
            insertNote.prepare(QStringLiteral("INSERT INTO notes VALUES(?,?,?)"));
            QSqlQuery insertChunk(database);
            insertChunk.prepare(QStringLiteral("INSERT INTO chunks VALUES(?,?,?,?,?)"));

            reply({{"event", "progress"}, {"done", 0}, {"total", total}, {"skipped", 0}});
            for (const auto &entry : snapshot.entries) {
                if (entry.directory)
                    continue;
                const auto loaded = DocumentFile::load(projectRoot, entry.path);
                if (!loaded.error.isEmpty()) {
                    ++skipped;
                } else {
                    seen.insert(entry.path);
                    const QString revision = QString::fromLatin1(
                        QCryptographicHash::hash(loaded.revision.bytes, QCryptographicHash::Sha256).toHex());
                    revisionQuery.bindValue(0, entry.path);
                    execute(revisionQuery);
                    const bool unchanged = revisionQuery.next() && revisionQuery.value(0).toString() == revision;
                    revisionQuery.finish();
                    if (!unchanged) {
                        remove.bindValue(0, entry.path);
                        execute(remove);
                        auto note = Markdown::searchDocument(DocumentFile::normalized(loaded.raw));
                        if (note.title.isEmpty())
                            note.title = QFileInfo(entry.name).completeBaseName();
                        insertNote.bindValue(0, entry.path);
                        insertNote.bindValue(1, revision);
                        insertNote.bindValue(2, note.title);
                        execute(insertNote);
                        if (note.sections.isEmpty())
                            note.sections.append({{}, {}, note.title});

                        for (const auto &section : note.sections) {
                            const QString content = section.text.isEmpty() ? section.heading : section.text;
                            for (const QString &chunk : model.passages(content)) {
                                const QString input = note.title + u' ' + section.heading + u' ' + chunk;
                                const auto vector = model.embed(input, false);
                                insertChunk.bindValue(0, entry.path);
                                insertChunk.bindValue(1, section.heading.isNull() ? QStringLiteral("") : section.heading);
                                insertChunk.bindValue(2, section.anchor.isNull() ? QStringLiteral("") : section.anchor);
                                insertChunk.bindValue(3, chunk);
                                insertChunk.bindValue(4, QByteArray(reinterpret_cast<const char *>(vector.constData()),
                                                                   vector.size() * sizeof(float)));
                                execute(insertChunk);
                            }
                        }
                    }
                }
                ++done;
                if (done == total || done % 10 == 0)
                    reply({{"event", "progress"}, {"done", done}, {"total", total}, {"skipped", skipped}});
            }
            QStringList removePaths;
            QSqlQuery known(database);
            if (!known.exec(QStringLiteral("SELECT path FROM notes")))
                throw std::runtime_error("Could not list the indexed notes.");
            while (known.next()) {
                const QString path = known.value(0).toString();
                if (!seen.contains(path))
                    removePaths.append(path);
            }
            known.finish();
            for (const QString &path : removePaths) {
                remove.bindValue(0, path);
                execute(remove);
            }
            statement(database, QStringLiteral("DELETE FROM metadata"));
            QSqlQuery updateVersion(database);
            updateVersion.prepare(QStringLiteral("INSERT INTO metadata VALUES(?)"));
            updateVersion.addBindValue(version);
            execute(updateVersion);
            if (!database.commit())
                throw std::runtime_error("Could not publish the updated search index.");
            m_cacheDirty = true; // the next query reloads the corpus once, from memory afterwards
            reply({{"event", "indexed"}, {"skipped", skipped}, {"total", total}});
        } catch (...) {
            database.rollback();
            throw;
        }
    }

    /**
     * Ranks by exact identifier and cosine similarity, then groups by note.
     */
    QJsonArray search(const QString &query)
    {
        QString expanded = query;
        for (auto item = dictionary.constBegin(); item != dictionary.constEnd(); ++item) {
            const QRegularExpression term(QStringLiteral(R"((?<![\p{L}\p{N}_])%1(?![\p{L}\p{N}_]))")
                                             .arg(QRegularExpression::escape(item.key())),
                                          QRegularExpression::CaseInsensitiveOption);
            if (term.match(query).hasMatch()) {
                for (const auto &value : item.value().toArray())
                    expanded += u' ' + value.toString();
            }
        }
        const auto vector = model.embed(expanded, true);
        const auto identifier = identifierPattern(query);
        struct Hit {
            QString path;
            QString title;
            QString heading;
            QString anchor;
            QString snippet;
            float score = 0;
            int exact = 0;
        };
        QHash<QString, Hit> best;
        const auto higher = [](const Hit &first, const Hit &second) {
            if (first.exact != second.exact)
                return first.exact > second.exact;
            if (first.score != second.score)
                return first.score > second.score;
            return first.path < second.path;
        };
        if (m_cacheDirty)
            refreshCache();
        const auto dimensions = qsizetype(vector.size());
        for (const auto &chunk : m_cache) {
            Hit hit{chunk.path, chunk.title, chunk.heading, chunk.anchor, chunk.snippet};
            const float *stored = m_cacheData.constData() + chunk.offset;
            for (qsizetype i = 0; i < dimensions; ++i)
                hit.score += stored[i] * vector[i];
            if (!identifier.pattern().isEmpty()) {
                if (identifier.match(hit.snippet).hasMatch())
                    hit.exact = 2;
                else if (identifier.match(QFileInfo(hit.path).completeBaseName() + u' '
                                          + hit.title + u' ' + hit.heading).hasMatch())
                    hit.exact = 1;
            }
            const auto previous = best.constFind(hit.path);
            if (previous == best.constEnd() || higher(hit, *previous))
                best.insert(hit.path, hit);
        }
        auto ordered = best.values();
        std::sort(ordered.begin(), ordered.end(), higher);
        QJsonArray results;
        for (const Hit &hit : ordered) {
            if ((!hit.exact && hit.score < kMinimumSemanticSimilarity)
                || WorkspaceFiles::resolve(projectRoot, hit.path).isEmpty())
                continue;
            results.append(QJsonObject{{"path", hit.path}, {"title", hit.title}, {"heading", hit.heading},
                                       {"anchor", hit.anchor}, {"folder", QFileInfo(hit.path).path()},
                                       {"snippet", excerpt(hit.snippet, query, identifier, hit.exact == 2)}});
            if (results.size() == 30)
                break;
        }
        return results;
    }

    /**
     * Replaces the project's local dictionary with validated JSON data.
     */
    void importDictionary(const QString &path)
    {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024)
            throw std::runtime_error("Could not read the search dictionary.");
        const auto document = QJsonDocument::fromJson(file.readAll());
        if (!document.isObject())
            throw std::runtime_error("Use a JSON object with terms mapped to nonempty arrays of strings.");
        const auto entries = document.object();
        for (auto entry = entries.constBegin(); entry != entries.constEnd(); ++entry) {
            const auto values = entry.value().toArray();
            if (entry.key().trimmed().isEmpty() || values.isEmpty()
                || std::any_of(values.begin(), values.end(), [](const auto &value) { return value.toString().trimmed().isEmpty(); }))
                throw std::runtime_error("Use a JSON object with terms mapped to nonempty arrays of strings.");
        }
        QSaveFile output(dictionaryFile);
        const auto bytes = document.toJson();
        if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit())
            throw std::runtime_error("Could not save the project search dictionary.");
        dictionary = entries;
    }

    void clear()
    {
        statement(database, QStringLiteral("DELETE FROM notes"));
        m_cacheDirty = true;
    }

private:
    /**
     * Loads every stored chunk and its vector into memory once per index update,
     * so repeated queries score against a flat buffer instead of re-reading SQLite.
     */
    void refreshCache()
    {
        m_cache.clear();
        m_cacheData.clear();
        QSqlQuery rows(database);
        if (!rows.exec(QStringLiteral("SELECT chunks.path, title, heading, anchor, snippet, vector FROM chunks JOIN notes USING(path) ORDER BY chunks.rowid")))
            throw std::runtime_error("The project search index could not be read.");
        while (rows.next()) {
            const QByteArray bytes = rows.value(5).toByteArray();
            if (bytes.size() % sizeof(float) != 0)
                continue;
            CachedChunk chunk{rows.value(0).toString(), rows.value(1).toString(), rows.value(2).toString(),
                             rows.value(3).toString(), rows.value(4).toString(), m_cacheData.size()};
            const qsizetype count = bytes.size() / sizeof(float);
            const qsizetype base = m_cacheData.size();
            m_cacheData.reserve(base + count);
            for (qsizetype i = 0; i < count; ++i) {
                float value = 0;
                std::memcpy(&value, bytes.constData() + i * sizeof(float), sizeof(float));
                m_cacheData.append(value);
            }
            m_cache.append(chunk);
        }
        m_cacheDirty = false;
    }

    EmbeddingModel model;
    QString projectRoot;
    QString dictionaryFile;
    QSqlDatabase database;
    QJsonObject dictionary;
    QVector<CachedChunk> m_cache;
    QVector<float> m_cacheData;
    bool m_cacheDirty = true;
};

}

int runSearchWorker(const QString &assets, const QString &projectRoot, const QString &dataDirectory)
{
    try {
        Index index(assets, projectRoot, dataDirectory);
        reply({{"event", "ready"}});
        std::string line;
        while (std::getline(std::cin, line)) {
            const auto request = QJsonDocument::fromJson(QByteArray::fromStdString(line)).object();
            const auto command = request.value(QStringLiteral("command")).toString();
            const auto id = request.value(QStringLiteral("id"));
            try {
                if (command == QStringLiteral("index"))
                    index.scan(request.value(QStringLiteral("rebuild")).toBool());
                else if (command == QStringLiteral("query"))
                    reply({{"event", "results"}, {"id", id},
                           {"items", index.search(request.value(QStringLiteral("text")).toString())}});
                else if (command == QStringLiteral("clear")) {
                    index.clear();
                    reply({{"event", "cleared"}});
                } else if (command == QStringLiteral("dictionary")) {
                    index.importDictionary(request.value(QStringLiteral("path")).toString());
                    reply({{"event", "dictionary"}});
                }
            } catch (const std::exception &) {
                const QString message = command == QStringLiteral("dictionary")
                    ? QStringLiteral("Could not import the dictionary. Use a JSON object of terms and arrays of strings.")
                    : QStringLiteral("The local search operation failed. Try again.");
                reply({{"event", "error"}, {"id", id}, {"message", message}});
            }
        }
        return 0;
    } catch (const std::exception &) {
        reply({{"event", "error"}, {"message", "Could not start local search. Check the bundled model and runtime."}});
        return 1;
    }
}
