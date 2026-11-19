#pragma once

#include "TakePlugin.h"

namespace exemplo {

// Plugin de exemplo em processo separado: um input "Contador de exemplo" e duas ações.
// "Contar" soma 1, desenha um quadro novo, atualiza os inputs e publica exemplo.contou;
// "Simular queda" encerra o processo com erro, para mostrar o Take reiniciando o plugin.
class ExemploPlugin final : public take::plugin::TakePlugin
{
public:
    static constexpr int CrashExitCode = 42;

    take::plugin::Manifest manifest() const override;
    void activate(take::plugin::PluginHost &host) override;
    void deactivate() override;
    bool runAction(const QString &actionId, take::InputId input) override;

private:
    void registerAll();
    bool count();
    void showOnInputs(const QString &frame);

    take::plugin::PluginHost *m_host = nullptr;
    int m_count = 0;
};

} // namespace exemplo
