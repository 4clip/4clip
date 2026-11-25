#pragma once

#include "BibleReading.h"
#include "Passage.h"
#include "PassageText.h"
#include "PluginTypes.h"

#include <QVariantMap>

#include <optional>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::biblia {

// O evento bible.changed (webhooks e API do 4clip): a declaração no manifesto e a publicação,
// uma vez, quando a leitura muda de passagem ou de versículo. Andar para a outra parte do mesmo
// versículo, ocultar, mostrar de novo ou redesenhar não é mudança. O que já estava ao abrir o
// preset também não: remember() anota a posição sem publicar. Com a versão ainda carregando, a
// mudança fica pendente e sai quando o texto chega (o próximo observe).
class BibleEvents
{
public:
    static inline const QString BibleChanged = QStringLiteral("bible.changed");

    explicit BibleEvents(plugin::PluginHost *host);

    // Para Manifest::events (textos traduzidos).
    static plugin::Event declaration();

    // Anota a posição atual sem publicar (preset aberto, inputs mudaram).
    void remember(const BibleReading &reading);
    // Publica se a passagem ou o versículo mudaram desde a última vez.
    void observe(const BibleReading &reading, const PassageText &text);

    // {version, reference, book, chapter, verse, text}; vazio sem passagem, sem a versão em
    // memória ou com o versículo sem texto. `reference` sem a versão ("João 3:16"), `version` é
    // a sigla e `text` o versículo inteiro, sem o número.
    static QVariantMap payload(const BibleReading &reading, const PassageText &text);

private:
    struct Mark
    {
        Passage passage;
        int verse = 0;

        bool operator==(const Mark &) const = default;
    };

    static Mark markOf(const BibleReading &reading) { return {reading.passage(), reading.verse()}; }

    plugin::PluginHost *m_host = nullptr;
    std::optional<Mark> m_mark;
};

} // namespace fourclip::biblia
