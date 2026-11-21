#pragma once

#include "CounterController.h"
#include "CounterPage.h"
#include "TakePlugin.h"

#include <QSet>

namespace exemplo {

// Plugin de exemplo em processo separado: um input "Contador de exemplo" e duas ações.
// "Contar" soma 1, desenha um quadro novo, atualiza os inputs e publica exemplo.contou;
// "Simular queda" encerra o processo com erro, para mostrar o Take reiniciando o plugin.
// Mostra também o que atravessa a ponte além do quadro: a página do servidor local (com o motor
// que desenha páginas), o controlador (CounterController) e o QML do pacote (qml/): a página de
// configuração e a aba do input.
class ExemploPlugin final : public take::plugin::TakePlugin
{
public:
    static constexpr int CrashExitCode = 42;

    take::plugin::Manifest manifest() const override;
    void activate(take::plugin::PluginHost &host) override;
    void deactivate() override;
    void inputsChanged() override;
    bool runAction(const QString &actionId, take::InputId input) override;

private:
    void registerAll();
    void openPage();
    bool count();
    void showOnInputs(const QString &frame);
    void showPageOnNewInputs();

    take::plugin::PluginHost *m_host = nullptr;
    CounterController m_counter;
    CounterPage m_page;
    QSet<take::InputId> m_paged; // inputs que já receberam a página
};

} // namespace exemplo
