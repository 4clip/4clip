#pragma once

#include "MeuHinarioTypes.h"

#include <QString>

namespace fourclip::meuhinario {

// Em que estrofe do hino está uma posição da apresentação (Presentation::verse), contada como
// o operador conta: 1ª, 2ª… estrofe; o refrão não conta (fica com o número da estrofe de antes).
// Usada pelo evento hymn.changed. Classe de valor, sem QObject.
struct StanzaPosition
{
    int stanza = 0;  // 1 = primeira estrofe; 0 antes dela (refrão no começo) ou na tela final
    int stanzas = 0; // estrofes do hino, sem o refrão
    bool chorus = false;
    bool end = false; // tela vazia que fecha a música
    QString firstLine;
    QString lines; // a estrofe inteira (todas as telas dela), linhas separadas por '\n'

    // Hino sem letra ou `verse` fora dele: tudo zerado, `end` = true.
    static StanzaPosition of(const Hymn &hymn, int verse);
    // O `verse` (Presentation::verse) da estrofe `stanza`, contada como acima (1 = primeira, o
    // refrão não conta); -1 se o hino não tem essa estrofe.
    static int verseOfStanza(const Hymn &hymn, int stanza);
    // O `verse` do primeiro refrão; -1 se o hino não tem refrão.
    static int verseOfChorus(const Hymn &hymn);
};

} // namespace fourclip::meuhinario
