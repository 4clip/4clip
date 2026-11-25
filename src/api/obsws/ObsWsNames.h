#pragma once

#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

namespace fourclip {

class AudioModel;
class InputModel;

// Como o obs-websocket vê as coisas do 4clip: cada input é uma cena e cada canal do mixer uma
// entrada (input) de áudio. O OBS identifica por nome (único) ou uuid, então aqui cada linha
// ganha os dois. Nome repetido ganha " (N)" a partir da segunda vez, com N = número da linha
// (o número do input na grade, ou do canal no mixer); se outra linha já se chama assim, N sobe
// até achar um nome livre, e o nome original de uma linha nunca muda por causa de outra. O uuid
// é um UUID v5 da chave estável ("input:<id>"; "audio:<linha>", que muda se os canais forem
// reordenados). Cada botão de transição é uma transição do OBS, com o nome do botão ("Fade",
// "Stinger 2") e o uuid desse nome ("transition:<nome>"), que acompanha o botão se ele trocar de
// posição e muda se ele trocar de tipo.
class ObsWsNames
{
public:
    struct Entry
    {
        int row = -1;
        QString name;
        QString uuid;
    };

    static ObsWsNames scenes(const InputModel &inputs);
    // Sem modelo (nullptr): nenhuma entrada.
    static ObsWsNames audioInputs(const AudioModel *audio);
    // Os nomes dos botões de transição, já únicos (TransitionButtonList::names).
    static ObsWsNames transitions(const QStringList &buttonNames);

    const QList<Entry> &entries() const { return m_entries; }
    // A linha com este uuid (se veio) ou nome; -1 se nenhuma. O uuid vence, como no OBS.
    int find(const QString &name, const QString &uuid) const;
    // nullptr se a linha não existe.
    const Entry *at(int row) const;

    // UUID v5 de `key` num espaço fixo do 4clip, sem chaves.
    static QString uuid(const QString &key);

private:
    ObsWsNames(const QStringList &names, const QStringList &keys);
    static QString freeName(const QString &name, int number, const QSet<QString> &taken);

    QList<Entry> m_entries;
};

} // namespace fourclip
