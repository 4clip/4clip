#pragma once

#include <QLoggingCategory>

// Plugins em processo separado: canal, processo, reinícios e o que o host recusou.
// Ative com QT_LOGGING_RULES="fourclip.plugins.external.debug=true".
Q_DECLARE_LOGGING_CATEGORY(lcPluginsExternal)
