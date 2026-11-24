#pragma once

#include <QString>

class QSettings;

namespace airo {

// Registro do esquema `airo://` para o usuário atual, para o navegador saber abrir o Airo.
//   macOS:   CFBundleURLTypes no Info.plist (cmake/Info.plist.in); nada a fazer aqui.
//   Linux:   MimeType=x-scheme-handler/airo no io.airo.studio.desktop instalado.
//   Windows: não há instalador; o Airo grava em HKEY_CURRENT_USER\Software\Classes\airo ao
//            iniciar (sem pedir administrador). Vale o último Airo aberto.
namespace UrlSchemeRegistration {

inline constexpr char WindowsClassKey[] = "HKEY_CURRENT_USER\\Software\\Classes\\airo";

// Linha de comando que o Windows executa: o programa e o link, os dois entre aspas.
QString openCommand(const QString &executablePath);
// Grava as chaves do protocolo em `classKey` (a chave ...\Classes\airo). false se já estavam
// certas e nada foi escrito.
bool write(QSettings &classKey, const QString &executablePath);
// No Windows, registra este executável. Nos outros sistemas não faz nada.
void registerForCurrentUser();

} // namespace UrlSchemeRegistration

} // namespace airo
