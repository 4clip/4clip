#pragma once

#include "CloudMessage.h"

#include <QObject>
#include <QPointer>

#include <functional>

template <typename T> class QFutureWatcher;

namespace fourclip {

// MD5 do arquivo inteiro, lido em pedaços numa thread do QThreadPool (a interface e o vídeo
// não esperam o disco). O Drive confere o arquivo pronto pelo md5Checksum.
class FileDigest : public QObject
{
    Q_OBJECT

public:
    static constexpr qint64 ReadBlockSize = 4 * 1024 * 1024;

    struct Result
    {
        QByteArray md5Hex; // minúsculas
        qint64 size = 0;
        CloudMessage error; // vazio = lido inteiro
    };
    using Done = std::function<void(const Result &)>;

    explicit FileDigest(QObject *parent = nullptr);
    ~FileDigest() override;

    // `done` chega na thread do Qt, depois de md5() voltar. Um cálculo por vez.
    void md5(const QString &filePath, Done done);
    // Esquece o cálculo em andamento (o `done` dele não é chamado).
    void cancel();

    static Result md5Now(const QString &filePath);

private:
    QPointer<QFutureWatcher<Result>> m_watcher;
};

} // namespace fourclip
