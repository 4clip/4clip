#pragma once

#include <QLoggingCategory>

// Categorias de log. Ative com, por exemplo:
//   QT_LOGGING_RULES="fourclip.switcher.debug=true"
Q_DECLARE_LOGGING_CATEGORY(lcSwitcher)
Q_DECLARE_LOGGING_CATEGORY(lcEngine)
Q_DECLARE_LOGGING_CATEGORY(lcLibobs) // mensagens informativas da própria libobs
Q_DECLARE_LOGGING_CATEGORY(lcOutput)
Q_DECLARE_LOGGING_CATEGORY(lcApp)
Q_DECLARE_LOGGING_CATEGORY(lcApi)
Q_DECLARE_LOGGING_CATEGORY(lcWebhooks)
Q_DECLARE_LOGGING_CATEGORY(lcMidi)
Q_DECLARE_LOGGING_CATEGORY(lcCloud)
Q_DECLARE_LOGGING_CATEGORY(lcUpdates) // atualização do próprio 4clip
Q_DECLARE_LOGGING_CATEGORY(lcPlugins) // plugins instalados: pacotes, atualizações e loja
Q_DECLARE_LOGGING_CATEGORY(lcAssistant) // assistente de IA: pedidos, ferramentas e falhas
Q_DECLARE_LOGGING_CATEGORY(lcLicense) // assinatura: licença, login da conta e servidor
