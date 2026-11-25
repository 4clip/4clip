#pragma once

#include "Input.h"

#include <QList>

#include <obs.hpp>

#include <vector>

namespace fourclip {

class ObsInputScenes;

// Marca como "showing" (obs_source_inc_showing) as cenas que o 4clip desenha fora do canal de
// saída da libobs: o preview e as miniaturas e os displays de um input. O program e os
// overlays a libobs marca sozinha; a prévia do rascunho, o ObsDraftPreview. Importa para a fonte de navegador: o CEF só
// desenha a página enquanto ela está "showing" e, com "Pausar fora do ar", a fecha quando deixa
// de estar. Por isso a página que pausa conta só no preview (e no program), não na grade.
//
// Segura uma referência de cada cena marcada: depois de refazer ou remover cenas, chame `show`
// de novo (ou `clear`) para soltá-las. Só na thread do Qt.
class ObsShownInputs
{
public:
    struct Views
    {
        InputId preview = NoInput;
        QList<InputId> grid; // miniaturas e displays de um input
    };

    ObsShownInputs() = default;
    ~ObsShownInputs();
    ObsShownInputs(const ObsShownInputs &) = delete;
    ObsShownInputs &operator=(const ObsShownInputs &) = delete;

    void show(const Views &views, const ObsInputScenes &scenes);
    void clear();

private:
    static std::vector<OBSSource> wanted(const Views &views, const ObsInputScenes &scenes);

    std::vector<OBSSource> m_shown;
};

} // namespace fourclip
