#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Uma mensagem do chat do assistente. Cartões (confirmação, escolha) começam pendentes e são
// resolvidos uma vez; depois ficam travados no histórico.
struct AssistantMessage
{
    enum class Kind {
        User,      // o que o operador escreveu
        Assistant, // texto da IA
        Action,    // ação executada (✓ PreviewInput · Câmera Geral) ou que falhou
        Confirm,   // cartão "Vai ao ar": Executar / Cancelar
        Choice,    // pergunta com botões
        Notice,    // aviso do 4clip (sem internet, a IA não respondeu)
    };
    enum class State { None, Pending, Done, Cancelled, Failed };

    int id = 0;
    Kind kind = Kind::Notice;
    QString text;
    QString detail;        // erro da ação, linha de apoio
    State state = State::None;
    bool danger = false;   // confirmação de parar (vermelha)
    QVariantList options;  // Choice: [{label, value, detail}]
    QString chosen;        // Choice: o valor escolhido

    static AssistantMessage of(Kind kind, const QString &text, const QString &detail = {}, State state = State::None)
    {
        AssistantMessage message;
        message.kind = kind;
        message.text = text;
        message.detail = detail;
        message.state = state;
        return message;
    }
};

// As mensagens do chat do assistente para o QML (delegate escolhido pelo papel `kind`).
class AssistantMessagesModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        MessageIdRole = Qt::UserRole + 1,
        KindRole,    // "user", "assistant", "action", "confirm", "choice", "notice"
        TextRole,
        DetailRole,
        StateRole,   // "status" no QML ("state" é do Item): "", "pending", "done", "cancelled", "failed"
        DangerRole,
        OptionsRole,
        ChosenRole,
    };

    explicit AssistantMessagesModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_messages.size()); }
    // Acrescenta e devolve o id dado à mensagem.
    int append(AssistantMessage message);
    // nullptr se o id não existe.
    const AssistantMessage *find(int id) const;
    // Resolve um cartão pendente (ou marca o resultado de uma ação). false se o id não existe.
    bool resolve(int id, AssistantMessage::State state, const QString &detail = {}, const QString &chosen = {});
    void clear();

    static QString kindKey(AssistantMessage::Kind kind);
    static QString stateKey(AssistantMessage::State state);

signals:
    void countChanged();

private:
    int rowOf(int id) const;

    QList<AssistantMessage> m_messages;
    int m_nextId = 1;
};

} // namespace fourclip
