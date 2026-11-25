#pragma once

#include "CloudDestination.h"

#include <QObject>
#include <QPointer>

#include <functional>

template <typename T> class QFutureWatcher;

namespace fourclip {

// Lê um pedaço do arquivo e calcula MD5 e SHA-256 numa thread do QThreadPool: o disco e o
// resumo de vários MiB nunca seguram a thread da interface (nem a do vídeo).
class FileChunkReader : public QObject
{
    Q_OBJECT

public:
    struct Result
    {
        UploadChunk chunk;
        CloudMessage error; // vazio = lido inteiro
    };
    using Done = std::function<void(const Result &)>;

    explicit FileChunkReader(QObject *parent = nullptr);
    ~FileChunkReader() override;

    // `done` chega na thread do Qt, depois de read() voltar. Uma leitura por vez.
    void read(const QString &filePath, qint64 offset, qint64 length, Done done);
    // Esquece a leitura em andamento (o `done` dela não é chamado).
    void cancel();

    // A leitura em si (roda fora da thread do Qt).
    static Result readNow(const QString &filePath, qint64 offset, qint64 length);

private:
    QPointer<QFutureWatcher<Result>> m_watcher;
};

} // namespace fourclip
