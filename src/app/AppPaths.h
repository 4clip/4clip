#pragma once

#include <QString>

namespace take::AppPaths {

// Pasta de dados do Take para `area` (webhooks, cloud, dados dos plugins internos). Com
// TAKE_SETTINGS=arquivo.ini, numa pasta ao lado do .ini: capturas e testes manuais não sujam os
// dados de quem usa o Take. Os plugins instalados (ExternalPluginsController::defaultRoot)
// continuam na pasta de sempre.
QString dataFolder(const QString &area);
// Um arquivo dentro de dataFolder(area) (histórico dos webhooks, fila de envio).
QString dataFile(const QString &area, const QString &name);

} // namespace take::AppPaths
