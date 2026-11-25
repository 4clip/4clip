#include "FileChunkReader.h"

#include "SigV4Signer.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>

#include <utility>

namespace fourclip {

FileChunkReader::FileChunkReader(QObject *parent)
    : QObject(parent)
{ }

FileChunkReader::~FileChunkReader()
{
    cancel();
}

void FileChunkReader::read(const QString &filePath, qint64 offset, qint64 length, Done done)
{
    cancel();
    auto *watcher = new QFutureWatcher<Result>(this);
    m_watcher = watcher;
    connect(watcher, &QFutureWatcher<Result>::finished, this, [this, watcher, done = std::move(done)] {
        watcher->deleteLater();
        if (m_watcher != watcher)
            return;
        m_watcher = nullptr;
        done(watcher->result());
    });
    watcher->setFuture(QtConcurrent::run(&FileChunkReader::readNow, filePath, offset, length));
}

void FileChunkReader::cancel()
{
    if (!m_watcher)
        return;
    // A leitura termina sozinha na outra thread; o resultado é descartado.
    m_watcher->disconnect(this);
    m_watcher->deleteLater();
    m_watcher = nullptr;
}

FileChunkReader::Result FileChunkReader::readNow(const QString &filePath, qint64 offset, qint64 length)
{
    Result result;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        result.error = CloudMessage::of("FileChunkReader",
            QT_TRANSLATE_NOOP("FileChunkReader", "Não foi possível ler %1: %2"), {filePath, file.errorString()});
        return result;
    }
    if (!file.seek(offset) || (result.chunk.data = file.read(length)).size() != length) {
        result.error = CloudMessage::of("FileChunkReader",
            QT_TRANSLATE_NOOP("FileChunkReader", "O arquivo %1 ficou menor do que era."), {filePath});
        return result;
    }
    result.chunk.offset = offset;
    result.chunk.md5 = QCryptographicHash::hash(result.chunk.data, QCryptographicHash::Md5);
    result.chunk.sha256Hex = SigV4Signer::sha256Hex(result.chunk.data);
    return result;
}

} // namespace fourclip
