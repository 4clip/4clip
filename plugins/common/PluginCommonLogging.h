#pragma once

#include <QLoggingCategory>

// Categoria de log da biblioteca comum dos plugins (rede, cache em disco, servidor local).
namespace airo::plugincommon {
Q_DECLARE_LOGGING_CATEGORY(lcPluginCommon)
} // namespace airo::plugincommon
