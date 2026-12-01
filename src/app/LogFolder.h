#pragma once

#include <QString>

// Pasta dos logs e dos minidumps do 4clip, e a arrumação dela.
namespace fourclip::LogFolder {

// <dados do 4clip>/logs (AppPaths::dataFolder). No Windows:
// %APPDATA%\4clip\4clip\logs.
QString path();

// Gira `base` (4clip.log) dentro de `folder`: 4clip.log → 4clip.1.log → 4clip.2.log... e apaga o
// que passar de `kept` arquivos no total (o atual incluído, que deixa de existir até reabrir).
void rotate(const QString &folder, const QString &base, int kept);

// Apaga os arquivos de `folder` que casam com `nameFilter` ("4clip-crash-*.dmp"), deixando só os
// `kept` mais novos (pela data de modificação).
void keepNewest(const QString &folder, const QString &nameFilter, int kept);

} // namespace fourclip::LogFolder
