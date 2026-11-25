#pragma once

#include <QString>

class QUrl;

namespace fourclip {

// Link `fourclip://open?preset=<nome>`: abre o 4clip (ou traz a janela para frente) com um preset.
// O link vem de fora (um site, outro programa): nada dele é confiado. O nome só serve para
// comparar com os nomes dos presets conhecidos; nunca vira caminho de arquivo.
struct OpenLink
{
    static constexpr int MaxUrlLength = 2048;
    static constexpr int MaxPresetNameLength = 120;

    bool recognized = false; // é um fourclip://open bem formado
    QString preset;          // nome pedido, já limpo; vazio se faltou ou não serve

    // Qualquer outra coisa (outro esquema, outro comando, URL grande demais) não é reconhecida.
    // No valor de `preset`, `+` e `%20` valem espaço.
    static OpenLink parse(const QUrl &url);
    // Nome sem espaços em volta; vazio se for longo demais ou tiver caractere de controle.
    static QString cleanPresetName(const QString &name);
};

} // namespace fourclip
