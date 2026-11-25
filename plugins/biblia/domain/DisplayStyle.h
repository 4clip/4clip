#pragma once

#include <QVariantMap>

namespace fourclip::biblia {

// Como um input Bíblia mostra a leitura (o bloco "EXIBIÇÃO" do mockup AddBible). Cada input tem
// o seu: o telão em tela cheia e a câmera em lower third andam juntos, cada um com o seu visual.
// Os padrões são os do mockup: Lower third, referência no topo, dividir versículos longos e um
// versículo por tela ligados, versão junto da referência desligada.
struct DisplayStyle
{
    enum class Model { Fullscreen, LowerThird, OverCamera };
    enum class ReferencePlace { Top, Bottom };

    Model model = Model::LowerThird;
    ReferencePlace reference = ReferencePlace::Top;
    bool split = true;      // versículo maior que a tela vira mais de uma tela
    bool oneVerse = true;   // desligado: junta versículos inteiros enquanto couberem
    bool showVersion = false;

    // {model: "full"|"lower"|"camera", reference: "top"|"bottom", split, oneVerse, showVersion}
    QVariantMap toMap() const;
    // Chave ausente ou valor desconhecido fica no padrão.
    static DisplayStyle fromMap(const QVariantMap &map);

    bool operator==(const DisplayStyle &) const = default;
};

} // namespace fourclip::biblia
