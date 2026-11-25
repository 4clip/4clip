#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QUrl>

namespace fourclip {

// Um pedido em andamento: o feed (na memória) ou o pacote (num arquivo, com o SHA-256 calculado
// enquanto chega). Emite finished() uma vez; depois disso, failed() diz se deu errado.
class UpdateTransfer : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // Para sem emitir finished(). O arquivo parcial fica para quem pediu apagar.
    virtual void abort() = 0;
    virtual bool failed() const = 0;
    virtual QString errorText() const = 0; // só para o log
    virtual qint64 received() const = 0;
    virtual QByteArray data() const = 0;   // fetch
    virtual QByteArray sha256() const = 0; // download

signals:
    void progress(qint64 received);
    void finished();
};

// A rede das atualizações. No app, QtUpdateNetwork; nos testes, uma falsa ou a de verdade
// contra um servidor em 127.0.0.1.
class UpdateNetwork
{
public:
    virtual ~UpdateNetwork() = default;

    // Arquivo pequeno para a memória; mais que maxBytes é falha.
    virtual UpdateTransfer *fetch(const QUrl &url, qint64 maxBytes, QObject *parent) = 0;
    // Para `filePath` (criado ou truncado); mais que maxBytes é falha.
    virtual UpdateTransfer *download(const QUrl &url, const QString &filePath, qint64 maxBytes, QObject *parent) = 0;
};

} // namespace fourclip
