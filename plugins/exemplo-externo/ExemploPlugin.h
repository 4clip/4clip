#pragma once

#include "CounterController.h"
#include "CounterPage.h"
#include "FourclipPlugin.h"

#include <QSet>

namespace exemplo {

// Plugin de exemplo em processo separado: um input "Contador de exemplo" e duas ações.
// "Contar" soma 1, desenha um quadro novo, atualiza os inputs e publica exemplo.contou;
// "Simular queda" encerra o processo com erro, para mostrar o 4clip reiniciando o plugin.
// Mostra também o que atravessa a ponte além do quadro: a página do servidor local (com o motor
// que desenha páginas), o controlador (CounterController) e o QML do pacote (qml/): a página de
// configuração e a aba do input.
class ExemploPlugin final : public fourclip::plugin::FourclipPlugin
{
public:
    static constexpr int CrashExitCode = 42;

    fourclip::plugin::Manifest manifest() const override;
    void activate(fourclip::plugin::PluginHost &host) override;
    void deactivate() override;
    void inputsChanged() override;
    bool runAction(const QString &actionId, fourclip::InputId input) override;

private:
    void registerAll();
    void openPage();
    bool count();
    void showOnInputs(const QString &frame);
    void showPageOnNewInputs();

    fourclip::plugin::PluginHost *m_host = nullptr;
    CounterController m_counter;
    CounterPage m_page;
    QSet<fourclip::InputId> m_paged; // inputs que já receberam a página
};

} // namespace exemplo
