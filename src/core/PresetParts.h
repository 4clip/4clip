#pragma once

#include <QString>
#include <QStringList>

namespace fourclip {

// Partes opcionais do preset ("O que o preset guarda", no diálogo Salvar preset). Inputs,
// abas e mixer vão sempre. Parte desligada não é gravada no .4clip e, ao abrir, fica com o
// padrão (como um preset antigo sem o campo).
//   - streaming: destinos, qualidade, encoder e áudio da transmissão (as chaves nunca: ficam
//     no cofre do sistema);
//   - shortcuts: os atalhos "só neste preset" (os gerais ficam neste computador);
//   - outputs: saídas externas e multiview (layout, quadros, telão).
struct PresetParts
{
    static inline const QString StreamingName = QStringLiteral("streaming");
    static inline const QString ShortcutsName = QStringLiteral("shortcuts");
    static inline const QString OutputsName = QStringLiteral("outputs");

    bool streaming = true;
    bool shortcuts = true;
    bool outputs = true;

    bool operator==(const PresetParts &) const = default;

    // Nomes das partes ligadas, na ordem acima (vão em "parts" no .4clip e para o QML).
    QStringList names() const;
    // Só as partes citadas ficam ligadas; nomes desconhecidos são ignorados.
    static PresetParts fromNames(const QStringList &names);
};

} // namespace fourclip
