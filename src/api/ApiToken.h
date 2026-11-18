#pragma once

#include <QString>

namespace take {

class SecretStore;

// Token de acesso principal da API (WebSocket e HTTP). Fica no cofre do sistema
// (SecretStore), nunca no QSettings nem no preset. Quem tem o token controla tudo.
class ApiToken
{
public:
    static constexpr int RandomBytes = 32;

    explicit ApiToken(SecretStore *secrets);

    // Vazio enquanto nenhum servidor foi ligado, ou se o cofre não deixou ler.
    QString value() const { return m_value; }
    bool isEmpty() const { return m_value.isEmpty(); }
    // O cofre recusou a leitura (acesso negado, bloqueado): o token pode existir lá.
    bool isUnreadable() const { return m_unreadable; }
    // O token atual. Se ainda não tem, lê de novo do cofre (pode ter sido liberado) e só gera
    // um se lá não existe: uma falha de leitura nunca sobrescreve o token salvo, senão todos
    // os aparelhos configurados perderiam o acesso. Vazio se o cofre continua recusando.
    QString ensure();
    // Troca o token (inclusive sobre um ilegível: é o operador pedindo). Quem usava o anterior
    // perde o acesso.
    QString regenerate();
    // Comparação em tempo constante (não revela quantos caracteres acertou). Token vazio
    // nunca confere.
    bool matches(const QString &candidate) const;
    // "stk_Q7vL••••••••": para mostrar sem revelar; vazio se não há token.
    QString masked() const;

    // "stk_" + 32 bytes aleatórios do sistema em base64url.
    static QString generate();
    // "stk_Q7vL••••••••" de qualquer token (também dos extras); vazio fica vazio.
    static QString mask(const QString &token);
    // SHA-256 do texto: o que se compara (e o que os tokens extras guardam na memória).
    static QByteArray digest(const QString &text);
    // Comparação em tempo constante de dois digest(); vazio nunca confere.
    static bool sameDigest(const QByteArray &expected, const QByteArray &given);

private:
    void load();

    SecretStore *m_secrets = nullptr;
    QString m_value;
    bool m_unreadable = false;
};

} // namespace take
