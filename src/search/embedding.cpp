#include "embedding.h"

// ONNX Runtime uses the MSVC spelling, which MinGW omits in strict C++ mode.
#if defined(__MINGW32__) && !defined(_stdcall)
#define _stdcall __stdcall
#define NOTICK_RESTORE_STDCALL
#endif
#define ORT_API_MANUAL_INIT
#include <onnxruntime_cxx_api.h>
#ifdef NOTICK_RESTORE_STDCALL
#undef _stdcall
#undef NOTICK_RESTORE_STDCALL
#endif
#include <sentencepiece_processor.h>

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QLibrary>
#include <QStringList>
#include <cmath>
#include <stdexcept>

namespace {

/**
 * Reads the model's associated tokenizer and computes an asset fingerprint.
 */
QByteArray digest(const QString &path)
{
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!file.open(QIODevice::ReadOnly) || !hash.addData(&file))
        throw std::runtime_error("The bundled model or tokenizer is missing or unreadable.");
    return hash.result().toHex();
}

}

/**
 * Keeps the runtime loaded until all inference objects have been released.
 */
struct EmbeddingModel::State
{
    QLibrary library;
    sentencepiece::SentencePieceProcessor tokenizer;
    std::unique_ptr<Ort::Env> environment;
    std::unique_ptr<Ort::Session> session;
    QString version;
};

EmbeddingModel::EmbeddingModel(const QString &directory) : m(std::make_unique<State>())
{
    const QDir assets(directory);
    const QString model = assets.filePath(QStringLiteral("model.onnx"));
    const QString tokenizer = assets.filePath(QStringLiteral("sentencepiece.bpe.model"));
    m->version = QString::fromLatin1(digest(model) + ':' + digest(tokenizer));
#ifdef Q_OS_WIN
    m->library.setFileName(assets.filePath(QStringLiteral("onnxruntime.dll")));
#else
    m->library.setFileName(assets.filePath(QStringLiteral("libonnxruntime.so")));
#endif
    const auto getApi = reinterpret_cast<decltype(&OrtGetApiBase)>(m->library.resolve("OrtGetApiBase"));
    if (!getApi || !getApi()->GetApi(ORT_API_VERSION))
        throw std::runtime_error("The bundled ONNX Runtime is missing or incompatible.");

    QFile vocabulary(tokenizer);
    if (!vocabulary.open(QIODevice::ReadOnly)
        || !m->tokenizer.LoadFromSerializedProto(vocabulary.readAll().toStdString()).ok())
        throw std::runtime_error("The bundled E5 tokenizer could not be loaded.");

    Ort::InitApi(getApi()->GetApi(ORT_API_VERSION));
    m->environment = std::make_unique<Ort::Env>(ORT_LOGGING_LEVEL_ERROR, "notick");
    m->environment->DisableTelemetryEvents();
    Ort::SessionOptions options;
    options.SetIntraOpNumThreads(2);
    options.SetInterOpNumThreads(1);
#ifdef Q_OS_WIN
    m->session = std::make_unique<Ort::Session>(*m->environment, model.toStdWString().c_str(), options);
#else
    m->session = std::make_unique<Ort::Session>(*m->environment, QFile::encodeName(model).constData(), options);
#endif
}

EmbeddingModel::~EmbeddingModel() = default;

QString EmbeddingModel::fingerprint() const { return m->version; }

QList<float> EmbeddingModel::embed(const QString &text, bool query) const
{
    const QString prefixed = (query ? QStringLiteral("query: ") : QStringLiteral("passage: ")) + text;
    std::vector<int> pieces;
    if (!m->tokenizer.Encode(prefixed.toUtf8().toStdString(), &pieces).ok())
        throw std::runtime_error("The E5 tokenizer could not process the text.");

    std::vector<int64_t> ids{0};
    for (const int piece : pieces) {
        if (ids.size() == 511)
            break;
        // XLM-R reserves the first four vocabulary slots for its special tokens.
        ids.push_back(piece == m->tokenizer.unk_id() ? 3 : piece + 1);
    }
    ids.push_back(2);
    std::vector<int64_t> mask(ids.size(), 1);
    std::vector<int64_t> types(ids.size(), 0);
    const int64_t shape[]{1, int64_t(ids.size())};
    const auto memory = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    std::vector<Ort::Value> tensors;
    const char *names[]{"input_ids", "attention_mask", "token_type_ids"};
    const char *output[]{"last_hidden_state"};
    for (auto *values : {&ids, &mask, &types})
        tensors.push_back(Ort::Value::CreateTensor<int64_t>(memory, values->data(), values->size(), shape, 2));
    const auto result = m->session->Run(Ort::RunOptions{nullptr}, names, tensors.data(),
                                       m->session->GetInputCount(), output, 1);
    const auto dimensions = result.front().GetTensorTypeAndShapeInfo().GetShape();
    if (dimensions.size() != 3 || dimensions[0] != 1
        || dimensions[1] != int64_t(ids.size()) || dimensions[2] != 384)
        throw std::runtime_error("The bundled model returned an unexpected embedding shape.");

    const float *hidden = result.front().GetTensorData<float>();
    QList<float> vector(384, 0.0F);
    for (size_t token = 0; token < ids.size(); ++token) {
        for (int column = 0; column < 384; ++column)
            vector[column] += hidden[token * 384 + column];
    }
    double norm = 0;
    for (float value : vector)
        norm += double(value) * value;
    if (!(norm > 0) || !std::isfinite(norm))
        throw std::runtime_error("The bundled model returned an invalid embedding.");
    for (float &value : vector)
        value = float(value / std::sqrt(norm));
    return vector;
}

QStringList EmbeddingModel::passages(const QString &text) const
{
    QStringList chunks;
    qsizetype start = 0;
    while (start < text.size()) {
        qsizetype end = qMin(start + 1100, text.size());
        for (;;) {
            if (end < text.size() && text[end].isLowSurrogate())
                --end;
            const qsizetype boundary = text.lastIndexOf(u' ', end - 1);
            if (end < text.size() && boundary > start + (end - start) / 2)
                end = boundary;
            std::vector<int> pieces;
            const QString candidate = QStringLiteral("passage: ") + text.sliced(start, end - start);
            if (!m->tokenizer.Encode(candidate.toUtf8().toStdString(), &pieces).ok())
                throw std::runtime_error("The E5 tokenizer could not split a passage.");
            if (pieces.size() <= 510)
                break;
            end = start + (end - start) / 2;
        }
        chunks.append(text.sliced(start, end - start).trimmed());
        if (end == text.size())
            break;
        const qsizetype overlap = qMax(start + 1, end - 120);
        const qsizetype boundary = text.indexOf(u' ', overlap);
        start = boundary >= overlap && boundary < end ? boundary + 1 : overlap;
        if (text[start].isLowSurrogate())
            ++start;
    }
    return chunks;
}
