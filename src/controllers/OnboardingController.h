#pragma once

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

class QSettings;

namespace fourclip {

// Boas-vindas (design/mockup/Onboarding) e o que este computador já viu delas e do tour. São
// preferências do computador (QSettings, como App.preferences), não do preset. Decide quando
// as boas-vindas aparecem ao abrir; quem mostra é o QML, o tour é o TourController.
class OnboardingController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // A caixa "Mostrar ao abrir o 4clip" das boas-vindas. Ligada até o operador desmarcar.
    Q_PROPERTY(bool showOnStartup READ showOnStartup WRITE setShowOnStartup NOTIFY showOnStartupChanged)
    // O link "Fazer o tour" da tela de presets fica em destaque até o tour ser feito uma vez.
    Q_PROPERTY(bool tourCompleted READ tourCompleted NOTIFY tourCompletedChanged)

public:
    explicit OnboardingController(QSettings *settings, QObject *parent = nullptr);

    bool showOnStartup() const { return m_showOnStartup; }
    void setShowOnStartup(bool on);
    // Só para a regra de welcomeAtStartup (e os testes): o QML não precisa dela.
    bool welcomeSeen() const { return m_welcomeSeen; }
    bool tourCompleted() const { return m_tourCompleted; }

    // Ao abrir o 4clip: na primeira vez sempre; depois, se a caixa continua marcada.
    Q_INVOKABLE bool welcomeAtStartup() const { return m_showOnStartup || !m_welcomeSeen; }
    // As boas-vindas fecharam (pular, explorar sozinho ou começar o tour).
    Q_INVOKABLE void markWelcomeSeen();
    // Configurações › Geral, "Rever as boas-vindas": quem mostra é a janela principal.
    Q_INVOKABLE void showWelcome() { emit welcomeRequested(); }
    void markTourCompleted();

signals:
    void showOnStartupChanged();
    void welcomeSeenChanged();
    void tourCompletedChanged();
    void welcomeRequested();

private:
    void store(const QString &key, bool value);

    QPointer<QSettings> m_settings;
    bool m_showOnStartup = true;
    bool m_welcomeSeen = false;
    bool m_tourCompleted = false;
};

} // namespace fourclip
