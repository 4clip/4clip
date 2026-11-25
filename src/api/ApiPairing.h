#pragma once

#include "ApiPairingLink.h"
#include "ApiPermissions.h"

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

class ApiTokenRegistry;

// Parear app mobile (App.api.pairing): "Gerar código" cria um código de 6 dígitos que vale por
// 5 minutos e uma vez só. O app manda {"type":"pair","code":…} pelo WebSocket, sem token, e
// recebe um token extra novo com as permissões do modelo "App mobile".
//
// Contra quem tenta adivinhar na rede da igreja: um código errado ou vencido conta como
// tentativa; com MaxFailuresPerWindow tentativas no último minuto (de qualquer conexão) o
// pareamento recusa tudo, até o código certo, até a janela passar ou o operador gerar outro
// código (cada código novo descarta o anterior, então zerar a janela não dá chances a mais).
// Sem código ativo não há o que adivinhar e a tentativa não conta. O WebSocket ainda derruba a
// conexão que errar MaxAttemptsPerConnection vezes. Com 5 por código, são 5 chances em 1 milhão.
class ApiPairing : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // "482 913" enquanto vale; vazio sem código ou depois de vencer/usar.
    Q_PROPERTY(QString code READ code NOTIFY codeChanged)
    Q_PROPERTY(bool active READ active NOTIFY codeChanged)
    // Havia um código e ele venceu sem ser usado.
    Q_PROPERTY(bool expired READ expired NOTIFY codeChanged)
    Q_PROPERTY(int secondsLeft READ secondsLeft NOTIFY secondsLeftChanged)
    // Nome do último aparelho pareado com o código atual; vazio até parear.
    Q_PROPERTY(QString pairedName READ pairedName NOTIFY codeChanged)
    Q_PROPERTY(int validMinutes READ validMinutes CONSTANT)
    // Chaves das permissões que o aparelho pareado recebe (modelo "App mobile", fixo).
    Q_PROPERTY(QStringList permissions READ permissionKeys CONSTANT)
    // O link do QR (fourclip://pair?...): só com código válido e o WebSocket ligado; vazio senão.
    Q_PROPERTY(QString link READ link NOTIFY linkChanged)

public:
    using Clock = std::function<QDateTime()>;

    static constexpr int CodeDigits = 6;
    static constexpr int ValiditySeconds = 5 * 60;
    static constexpr int MaxFailuresPerWindow = 5;
    static constexpr int FailureWindowSeconds = 60;
    static constexpr int MaxAttemptsPerConnection = 3;

    enum class Outcome {
        Paired,
        InvalidCode,     // nenhum código, ou outro
        Expired,         // o código certo, vencido
        TooManyAttempts, // janela de tentativas cheia
        Failed,          // o cofre recusou guardar o token novo
    };

    struct Result
    {
        Outcome outcome = Outcome::InvalidCode;
        QString token; // o segredo do token novo (só em Paired)
        ApiPermissions permissions;
    };

    struct Parts
    {
        ApiTokenRegistry *tokens = nullptr;
        Clock clock; // vazio: o relógio do sistema
    };

    explicit ApiPairing(Parts parts, QObject *parent = nullptr);

    QString code() const;
    bool active() const;
    bool expired() const { return !m_code.isEmpty() && !active(); }
    int secondsLeft() const;
    QString pairedName() const { return m_pairedName; }
    static int validMinutes() { return ValiditySeconds / 60; }
    static QStringList permissionKeys();
    QString link() const { return m_link; }
    // Onde o app encontra o 4clip (o ApiController avisa quando IP, portas ou servidores mudam).
    void setEndpoint(const ApiEndpoint &endpoint);

    // Código novo; o anterior deixa de valer e a janela de tentativas erradas zera.
    Q_INVOKABLE void generate();
    // Pedido de pareamento de um cliente ("client" vira o nome do token).
    Result pair(const QString &candidate, const QString &client);
    // Os dígitos do código atual, para testes.
    QString digits() const { return m_code; }
    // Um passo da contagem regressiva (o QTimer chama a cada segundo); público para testes.
    void tick();

signals:
    void codeChanged();
    void secondsLeftChanged();
    void linkChanged();

private:
    Result issueToken(const QString &client);
    void updateLink();
    bool locked();
    void countFailure();
    QDateTime now() const;
    static QString newCode();

    ApiTokenRegistry *m_tokens = nullptr;
    Clock m_clock;
    QString m_code; // só dígitos; vazio sem código
    QDateTime m_expiresAt;
    QString m_pairedName;
    QList<QDateTime> m_failures;
    QTimer m_countdown;
    int m_shownSeconds = 0;
    ApiEndpoint m_endpoint;
    QString m_link;
};

} // namespace fourclip
