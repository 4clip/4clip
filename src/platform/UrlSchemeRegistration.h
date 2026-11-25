#pragma once

#include <QString>

class QSettings;

namespace fourclip {

// Registro do esquema `fourclip://` para o usuário atual, para o navegador saber abrir o 4clip.
//   macOS:   CFBundleURLTypes no Info.plist (cmake/Info.plist.in); nada a fazer aqui.
//   Linux:   MimeType=x-scheme-handler/fourclip no io.fourclip.studio.desktop instalado.
//   Windows: não há instalador; o 4clip grava em HKEY_CURRENT_USER\Software\Classes\fourclip ao
//            iniciar (sem pedir administrador). Vale o último 4clip aberto.
namespace UrlSchemeRegistration {

inline constexpr char WindowsClassKey[] = "HKEY_CURRENT_USER\\Software\\Classes\\fourclip";

// Linha de comando que o Windows executa: o programa e o link, os dois entre aspas.
QString openCommand(const QString &executablePath);
// Grava as chaves do protocolo em `classKey` (a chave ...\Classes\fourclip). false se já estavam
// certas e nada foi escrito.
bool write(QSettings &classKey, const QString &executablePath);
// No Windows, registra este executável. Nos outros sistemas não faz nada.
void registerForCurrentUser();

} // namespace UrlSchemeRegistration

} // namespace fourclip
