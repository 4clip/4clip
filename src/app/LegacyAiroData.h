#pragma once

#include <QString>

class QSettings;

namespace fourclip::LegacyAiroData {

// Nas 0.1.x o app se chamava Airo: configurações e dados ficavam com o nome antigo
// (QSettings "Airo"/"Airo", <dados do app>/Airo/Airo). Na primeira vez que o 4clip abre, o que
// existir é copiado para o lugar novo; o antigo fica intacto (presets e caminhos gravados nele
// continuam valendo, e voltar à 0.1.x ainda funciona).

inline constexpr auto LegacyName = "Airo";

// Copia todas as chaves de `legacy` para `current`, só se `current` está vazio. true se copiou.
bool migrateSettings(const QSettings &legacy, QSettings &current);
// Copia a pasta `legacy` (com subpastas) para `current`, só se `current` não existe. true se copiou.
bool migrateFolder(const QString &legacy, const QString &current);
// A pasta de dados das 0.1.x a partir da atual: <base>/<org>/<app> vira <base>/Airo/Airo.
QString legacyDataFolder(const QString &currentDataFolder);

// Tudo acima, com os lugares de verdade. Fica de fora com FOURCLIP_SETTINGS (configurações à parte).
void migrate();

} // namespace fourclip::LegacyAiroData
