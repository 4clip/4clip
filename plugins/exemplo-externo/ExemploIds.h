#pragma once

#include <QString>

// Ids do plugin de exemplo: contrato público (vão em atalhos, gatilhos e presets) e iguais aos
// declarados no plugin.json.
namespace exemplo {

inline const QString PluginId = QStringLiteral("io.fourclip.exemplo");
inline const QString CounterType = QStringLiteral("contador");
inline const QString CountAction = QStringLiteral("io.fourclip.exemplo.contar");
inline const QString CrashAction = QStringLiteral("io.fourclip.exemplo.cair");
inline const QString CountedEvent = QStringLiteral("exemplo.contou");
// QML do pacote, relativo à pasta dele (o 4clip confere e carrega de lá).
inline const QString SettingsQml = QStringLiteral("qml/ContadorConfig.qml");
inline const QString TabQml = QStringLiteral("qml/ContadorAba.qml");

} // namespace exemplo
