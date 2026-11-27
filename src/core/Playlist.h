#pragma once

#include "InputId.h"

#include <QList>
#include <QString>
#include <QVariantMap>

namespace fourclip {

// Um passo da Playlist: o input que vai ao ar e quanto tempo ele fica antes do próximo.
struct PlaylistEntry
{
    InputId input = NoInput;
    int durationMs = 0;
    // "Auto": fica no ar o tempo do vídeo. Sem a duração do arquivo, vale durationMs.
    bool autoDuration = false;

    bool operator==(const PlaylistEntry &) const = default;

    // Tempo deste item: o do vídeo em Auto (quando conhecido), senão durationMs.
    int effectiveDurationMs(int mediaDurationMs) const;
};

// Playlist do rodapé (a Playlist do vMix): uma sequência de inputs que vai ao ar sozinha, cada
// um pelo seu tempo, com a mesma transição entre eles. Fica no preset. Quem toca é o
// PlaylistController; aqui só os dados e as regras de valor.
struct Playlist
{
    static constexpr int MinDurationMs = 1000;            // menos que isso nem termina a transição
    static constexpr int MaxDurationMs = 60 * 60 * 1000;  // uma hora por item
    static constexpr int DefaultDurationMs = 10 * 1000;   // o padrão do vMix
    static constexpr int MaxEntries = 100;

    // Transição entre os itens: o nome de um botão de transição ("Fade", "Wipe"...), CutName
    // para corte seco ou vazio para o Quick Play (a transição própria do input ou o botão 1).
    // Um nome que deixou de existir (botão trocado de tipo) também vira Quick Play.
    static QString cutName() { return QStringLiteral("Cut"); }

    QList<PlaylistEntry> entries;
    QString transition;
    bool loop = true; // no fim, volta ao primeiro; desligado, a Playlist para no último

    bool operator==(const Playlist &) const = default;

    // Posição depois de `index`: o seguinte, o primeiro (com loop) ou -1 (fim).
    int nextIndex(int index) const;

    // Onde fica a posição `index` depois de mover o item `from` para `to` (-1 continua -1).
    static int indexAfterMove(int index, int from, int to);

    static int clampDuration(int ms);
    // "10" (segundos), "1:30" ou "1:02:00" -> ms dentro dos limites; -1 se não é um tempo.
    static int parseDurationMs(const QString &text);

    // Chaves: entries [{input, durationMs, auto}], transition, loop. "auto" só aparece ligado.
    QVariantMap toMap() const;
    // Lê sem confiar no arquivo: tempos fora dos limites são ajustados e itens além de
    // MaxEntries ficam de fora. Inputs que não existem saem no PlaylistController.
    static Playlist fromMap(const QVariantMap &map);
};

} // namespace fourclip
