#pragma once

#include "AssistantKey.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class QSettings;

namespace fourclip {

class SecretStore;

// Configurações › Assistente: ligar o assistente (beta, desligado por padrão) e a chave de API
// da Anthropic. Vale para o computador: o ligado fica no QSettings, a chave no cofre do sistema.
class AssistantSettingsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    // Mostra o botão do assistente na lateral da tela principal.
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(bool hasKey READ hasKey NOTIFY keyChanged)
    // "sk-ant-…a1b2"; vazio sem chave. A chave inteira nunca volta para a tela.
    Q_PROPERTY(QString maskedKey READ maskedKey NOTIFY keyChanged)

public:
    static inline const QString EnabledKey = QStringLiteral("assistant/enabled");

    AssistantSettingsController(QSettings *settings, SecretStore *secrets, QObject *parent = nullptr);

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    bool hasKey() const { return !m_masked.isEmpty(); }
    QString maskedKey() const { return m_masked; }
    // A chave inteira, para o cliente de IA (nunca para o QML).
    QString key() const { return m_key.value(); }

    // Guarda a chave colada (vazia apaga). false se o cofre do sistema recusou.
    Q_INVOKABLE bool saveKey(const QString &key);
    Q_INVOKABLE void clearKey();

signals:
    void enabledChanged();
    void keyChanged();

private:
    void refreshKey();

    QSettings *m_settings = nullptr;
    AssistantKey m_key;
    bool m_enabled = false;
    QString m_masked; // guardada para não ler o cofre a cada vez que o QML pergunta
};

} // namespace fourclip
