#pragma once

#include <QList>
#include <QString>
#include <memory>

/**
 * Runs the bundled multilingual E5 model on the CPU in the search process.
 */
class EmbeddingModel
{
public:
    explicit EmbeddingModel(const QString &directory);
    ~EmbeddingModel();

    /**
     * Encodes text with E5's query or passage prefix and normalizes the output.
     */
    QList<float> embed(const QString &text, bool query) const;

    /**
     * Splits oversized passages at text boundaries with overlap.
     */
    QStringList passages(const QString &text) const;
    QString fingerprint() const;

private:
    struct State;
    std::unique_ptr<State> m;
};
