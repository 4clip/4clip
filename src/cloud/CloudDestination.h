#pragma once

#include "CloudMessage.h"

#include <QByteArray>
#include <QDateTime>
#include <QJsonObject>
#include <QString>

#include <functional>
#include <utility>

namespace fourclip {

// O arquivo que vai para a nuvem e o que o nome remoto precisa ({preset}/{data}).
struct UploadSource
{
    QString filePath;
    qint64 size = 0;
    QString presetName;
    QDateTime recordedAt;
};

// Um pedaço do arquivo já lido do disco (fora da thread da interface), com os resumos
// que os provedores pedem para conferir a integridade.
struct UploadChunk
{
    qint64 offset = 0;
    QByteArray data;
    QByteArray md5;       // binário (16 bytes)
    QByteArray sha256Hex; // hexadecimal, minúsculas
};

// Onde o arquivo ficou: link (Drive) ou balde e chave (S3).
struct CloudLocation
{
    QString provider;  // "s3", "drive"
    QString container; // balde (S3) ou pasta (Drive)
    QString path;      // chave (S3) ou id do arquivo (Drive)
    QString link;      // endereço para abrir, quando existe

    bool isEmpty() const { return path.isEmpty(); }
};

// Resposta de cada passo do provedor.
struct CloudResult
{
    enum class Status {
        Ok,
        Retry,     // falha passageira (rede, 5xx, 429): tentar de novo mais tarde
        Restart,   // a sessão de envio sumiu no provedor: recomeçar do zero
        Failed,    // erro que não se resolve sozinho (credencial, balde inexistente)
        Cancelled, // interrompido por cancel() (pausa)
    };

    Status status = Status::Ok;
    CloudMessage error;
    QJsonObject state;        // estado de retomada atualizado (serializável, sem segredos)
    qint64 confirmedBytes = 0; // bytes que o provedor já confirmou, do começo do arquivo
    CloudLocation location;   // preenchido por finish()

    bool ok() const { return status == Status::Ok; }
    static CloudResult failure(Status status, CloudMessage error)
    {
        CloudResult result;
        result.status = status;
        result.error = std::move(error);
        return result;
    }
};

// Provedor de nuvem (S3 e compatíveis; Google Drive). Envio retomável em pedaços: o estado de
// retomada é um JSON guardado no UploadJob, então a fila sobrevive ao fechar o app.
// Contrato: um envio por vez (testConnection pode correr junto); `done` é chamado uma vez,
// sempre depois de o método voltar, na thread do Qt. Nada aqui bloqueia (rede assíncrona; o disco é lido pelo FileChunkReader).
class CloudDestination
{
public:
    using Done = std::function<void(const CloudResult &)>;

    virtual ~CloudDestination() = default;

    virtual QString id() const = 0;
    // Tamanho dos pedaços para um arquivo deste tamanho. Todos iguais, menos o último.
    virtual qint64 chunkSize(qint64 fileSize) const = 0;

    // Abre a sessão de envio. Ok traz o estado inicial (confirmedBytes = 0).
    virtual void begin(const UploadSource &source, Done done) = 0;
    // Pergunta ao provedor o que já chegou. Ok traz o estado conferido e confirmedBytes.
    // Restart quando a sessão expirou ou sumiu.
    virtual void resume(const UploadSource &source, const QJsonObject &state, Done done) = 0;
    // Envia um pedaço que começa em `chunk.offset` (sempre o confirmedBytes atual).
    virtual void sendChunk(const QJsonObject &state, const UploadChunk &chunk, Done done) = 0;
    // Conclui e confere a integridade (tamanho e resumo do que ficou no provedor).
    virtual void finish(const UploadSource &source, const QJsonObject &state, Done done) = 0;
    // Desiste da sessão no provedor (as partes enviadas são apagadas lá).
    virtual void abort(const QJsonObject &state, Done done) = 0;
    // Confere credenciais e destino sem enviar nada.
    virtual void testConnection(Done done) = 0;
    // Interrompe o pedido em andamento; o `done` dele chega com Cancelled.
    virtual void cancel() = 0;
};

} // namespace fourclip
