#pragma once

#include "CloudDestination.h"

#include <QDateTime>
#include <QJsonObject>
#include <QString>

#include <optional>

namespace fourclip {

// Um arquivo na fila de envio para a nuvem. Valor simples, sem QObject; a fila guarda em JSON
// (nunca segredos: o estado de retomada só tem ids de sessão do provedor).
struct UploadJob
{
    // De onde veio o arquivo. Valores gravados na fila: só acrescente no fim.
    enum class Kind { Program, Iso, Replay };
    enum class State {
        Pending,   // esperando a vez (ou a próxima tentativa, em `nextAttemptAt`)
        Uploading, // enviando agora
        Paused,    // começou e parou (transmissão no ar, envio desligado); retoma de onde parou
        Uploaded,  // confirmado no provedor
        Failed,    // desistiu: arquivo sumiu, credencial errada ou tentativas esgotadas
    };

    // Tentativas automáticas antes de virar Failed (o operador ainda pode "tentar de novo").
    // Contam as falhas seguidas: o envio que avança entre uma queda e outra zera a conta.
    static constexpr int MaxAutomaticAttempts = 6;
    // Recomeços do zero (sessão sumiu, conferência final não bateu) antes de virar Failed. À
    // parte e baixo: cada recomeço reenvia o arquivo inteiro.
    static constexpr int MaxAutomaticRestarts = 2;

    QString id;
    QString filePath;
    qint64 size = 0;
    Kind kind = Kind::Program;
    QString destinationId; // "s3", "drive"
    QString presetName;
    QDateTime recordedAt;

    State state = State::Pending;
    qint64 bytesSent = 0;
    QJsonObject resumeState; // do provedor (CloudResult::state)
    int attempts = 0;        // falhas seguidas
    int restarts = 0;        // recomeços do zero seguidos
    QDateTime nextAttemptAt; // vazio = já pode
    CloudMessage error;      // traduzido só ao mostrar
    CloudLocation location;
    QDateTime confirmedAt;
    bool localDeleted = false;

    static UploadJob create(const QString &filePath, qint64 size, Kind kind, const QString &destinationId);
    UploadSource source() const { return {filePath, size, presetName, recordedAt}; }
    bool isFinished() const { return state == State::Uploaded || state == State::Failed; }
    // Pode começar agora (pendente ou pausado, e a espera da tentativa já passou).
    bool isReady(const QDateTime &now) const;

    // Espera antes da tentativa `attempt` (1 = a primeira nova tentativa): 30 s, 2 min, 10 min,
    // 30 min, 1 h…
    static qint64 retryDelayMs(int attempt);

    // Nomes gravados na fila e mostrados à tela/webhooks: "program", "iso", "replay";
    // "pending", "uploading", "paused", "uploaded", "failed".
    static QString kindName(Kind kind);
    static QString stateName(State state);
    QString fileName() const;

    QJsonObject toJson() const;
    static std::optional<UploadJob> fromJson(const QJsonObject &json);
};

} // namespace fourclip
