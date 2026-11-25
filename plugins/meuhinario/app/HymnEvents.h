#pragma once

#include "Presentation.h"
#include "PluginTypes.h"

#include <QHash>
#include <QString>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::meuhinario {

// O evento hymn.changed (webhooks e API do 4clip): a declaração dele no manifesto e a
// publicação quando uma apresentação troca de hino ou de estrofe. Andar telas dentro da mesma
// estrofe, parar, mostrar de novo ou redesenhar não é troca. O que já estava ao abrir o preset
// também não: remember() anota a posição sem publicar.
class HymnEvents
{
public:
    static inline const QString HymnChanged = QStringLiteral("hymn.changed");

    explicit HymnEvents(plugin::PluginHost *host);

    // Para Manifest::events (textos traduzidos).
    static plugin::Event declaration();

    // Esquece as posições: a próxima vez que cada apresentação aparecer só será anotada.
    void reset();
    // Anota as posições atuais sem publicar (preset aberto, inputs mudaram).
    void rememberAll(const QHash<QString, Presentation> &presentations);
    // Publica se a apresentação mudou de hino ou de estrofe desde a última vez.
    void observe(const QString &presentation, const Presentation &show);

    // {presentation, hymnal, number, title, stanza, stanzas, chorus, text}; vazio na tela final
    // ou sem hino. `presentation` ("main" ou outra) separa telão e retorno ligados a apresentações
    // diferentes: cada uma publica o próprio hymn.changed.
    static QVariantMap payload(const QString &presentation, const Presentation &show);

private:
    struct Mark
    {
        int hymnId = 0;
        int verse = 0;

        bool operator==(const Mark &) const = default;
    };

    static Mark markOf(const Presentation &show);

    plugin::PluginHost *m_host = nullptr;
    QHash<QString, Mark> m_marks;
};

} // namespace fourclip::meuhinario
