#pragma once

#include <QString>

namespace fourclip::AppPaths {

// Pasta de dados do 4clip para `area` (webhooks, cloud, dados dos plugins internos). Com
// FOURCLIP_SETTINGS=arquivo.ini, numa pasta ao lado do .ini: capturas e testes manuais não sujam os
// dados de quem usa o 4clip. Os plugins instalados (ExternalPluginsController::defaultRoot)
// continuam na pasta de sempre.
QString dataFolder(const QString &area);
// Um arquivo dentro de dataFolder(area) (histórico dos webhooks, fila de envio).
QString dataFile(const QString &area, const QString &name);

} // namespace fourclip::AppPaths
