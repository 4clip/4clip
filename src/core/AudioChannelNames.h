#pragma once

#include "AudioChannel.h"

#include <QCoreApplication>
#include <QList>
#include <QString>

namespace fourclip {

// Nomes dos canais do mixer: o sugerido para um canal novo (enquanto o operador não digita) e
// o aviso de nome repetido (só avisa; dois canais podem ter o mesmo nome).
class AudioChannelNames
{
    Q_DECLARE_TR_FUNCTIONS(AudioChannelNames)

public:
    static constexpr int MaxLength = 24;

    // O que se sabe do aparelho escolhido para sugerir o nome.
    struct Device
    {
        bool builtIn = false;
        int inputs = 2;
    };

    // Microfone embutido → "Microfone do Mac"; par de interface ou linha → "Mesa de som";
    // entrada única → "Microfone 1", "Microfone 2"... Sempre um nome que nenhum canal usa.
    static QString suggested(const Device &device, const QList<AudioChannel> &channels);
    // Sem espaços nas pontas e no máximo MaxLength letras.
    static QString cleaned(const QString &name);
    // O canal (que não `except`) com o mesmo nome, sem diferenciar maiúsculas; vazio se nenhum.
    static QString duplicateOf(const QString &name, const QList<AudioChannel> &channels, AudioChannelId except);

private:
    static bool taken(const QString &name, const QList<AudioChannel> &channels);
    static QString numbered(const QString &pattern, const QList<AudioChannel> &channels, int first);
};

} // namespace fourclip
