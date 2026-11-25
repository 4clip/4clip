#pragma once

#include "AiClient.h"
#include "ApiPermissions.h"
#include "AssistantCalls.h"
#include "AssistantMessagesModel.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class ApiFunctions;
class ApiState;
class InputModel;

// O assistente de IA (docs/ASSISTENTE.md): o operador escreve, a IA responde e pede ferramentas,
// e as ferramentas rodam pelas funções da API, com confirmação do operador antes do que vai ao ar.
//
// A IA nunca mexe no estado sozinha: ela só escolhe a função e os parâmetros. Quem valida e
// executa é ApiFunctions (as mesmas regras dos botões); quem decide quando pedir confirmação é
// AssistantCalls. O QML só mostra as mensagens e chama send/confirm/cancel/choose.
class AssistantController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(fourclip::AssistantMessagesModel *messages READ messages CONSTANT)
    // Esperando a IA responder (mostra "pensando").
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    // Um cartão espera o operador: o campo de texto fica desligado até ele responder.
    Q_PROPERTY(bool waitingOperator READ waitingOperator NOTIFY waitingOperatorChanged)

public:
    // Idas e voltas com a IA por pedido do operador. Passou disso, o assistente para: protege
    // contra uma IA que fica chamando ferramentas sem fim.
    static constexpr int MaxRoundsPerRequest = 8;

    struct Deps
    {
        ApiFunctions *functions = nullptr;
        ApiState *state = nullptr;
        InputModel *inputs = nullptr;
        AiClient *client = nullptr;
    };

    explicit AssistantController(Deps deps, QObject *parent = nullptr);
    ~AssistantController() override;

    AssistantMessagesModel *messages() const { return m_messages; }
    bool busy() const { return m_busy; }
    bool waitingOperator() const { return m_calls.waiting(); }
    void setPermissions(ApiPermissions permissions) { m_calls.setPermissions(permissions); }

    // false (e nada acontece) se o texto está vazio, se a IA ainda está respondendo ou se um
    // cartão espera o operador.
    Q_INVOKABLE bool send(const QString &text);
    Q_INVOKABLE void confirm(int messageId);
    Q_INVOKABLE void cancel(int messageId);
    Q_INVOKABLE void choose(int messageId, const QString &value);
    // Apaga a conversa e desiste da resposta em andamento.
    Q_INVOKABLE void clear();

signals:
    void busyChanged();
    void waitingOperatorChanged();

private:
    void request();
    void onReply(const AiReply &reply);
    void acceptReply(const AiReply &reply);
    // Depois de cada ferramenta resolvida: se não falta nenhuma, os resultados voltam para a IA.
    void continueAfterCalls();
    // Para o pedido com um aviso e volta a conversa ao último ponto estável.
    void stopWith(const QString &notice);
    AiRequest buildRequest() const;
    // O estado do 4clip agora, como vai para a IA.
    QJsonObject context() const;
    void setBusy(bool busy);
    void updateWaiting();

    Deps m_deps;
    AssistantMessagesModel *m_messages = nullptr;
    AssistantCalls m_calls;
    QList<AiTurn> m_turns;
    qsizetype m_stableTurns = 0; // turnos até a última resposta sem ferramentas pendentes
    int m_rounds = 0;
    quint64 m_generation = 0; // muda no clear(): resposta antiga que chegar depois é ignorada
    bool m_busy = false;
    bool m_waiting = false;
};

} // namespace fourclip
