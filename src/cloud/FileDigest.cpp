#include "FileDigest.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>

#include <utility>

namespace fourclip {

FileDigest::FileDigest(QObject *parent)
    : QObject(parent)
{ }

FileDigest::~FileDigest()
{
    cancel();
}

void FileDigest::md5(const QString &filePath, Done done)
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
    watcher->setFuture(QtConcurrent::run(&FileDigest::md5Now, filePath));
}

void FileDigest::cancel()
{
    if (!m_watcher)
        return;
    m_watcher->disconnect(this);
    m_watcher->deleteLater();
    m_watcher = nullptr;
}

namespace {

CloudMessage unreadable(const QFile &file)
{
    return CloudMessage::of("FileDigest", QT_TRANSLATE_NOOP("FileDigest", "Não foi possível ler %1: %2"),
        {file.fileName(), file.errorString()});
}

} // namespace

FileDigest::Result FileDigest::md5Now(const QString &filePath)
{
    Result result;
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        result.error = unreadable(file);
        return result;
    }
    QCryptographicHash hash(QCryptographicHash::Md5);
    while (!file.atEnd()) {
        const QByteArray block = file.read(ReadBlockSize);
        if (block.isEmpty() && file.error() != QFileDevice::NoError) {
            result.error = unreadable(file);
            return result;
        }
        hash.addData(block);
        result.size += block.size();
    }
    result.md5Hex = hash.result().toHex();
    return result;
}

} // namespace fourclip
