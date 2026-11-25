#pragma once

#include "ApiFunctions.h"
#include "ApiTargets.h"

#include <QCoreApplication>

#include <functional>
#include <utility>

namespace fourclip {

// Funções de áudio da API, com os nomes do vMix: volume e mudo de um canal do mixer, envio do
// canal aos buses, volume e mudo do Master e liga/desliga de cada bus. Todas exigem a permissão
// Áudio. O "input" destas funções é o canal do mixer: o nome dele ou o número da faixa (1 = a
// primeira da esquerda). As regras são as dos botões: AudioModel e AudioRouting.
class ApiAudioFunctions
{
    Q_DECLARE_TR_FUNCTIONS(ApiAudioFunctions)

public:
    using Function = std::function<ApiResult(const ApiParams &)>;
    using Register = std::function<void(const QString &name, Function function)>;

    explicit ApiAudioFunctions(ApiAudioTargets targets);

    void addTo(const Register &add);

private:
    enum class Change { Toggle, On, Off };

    struct ChannelParam
    {
        int row = -1;
        QString error;
    };

    void addChannelFunctions(const Register &add);
    void addMasterFunctions(const Register &add);
    void addBusFunctions(const Register &add);

    ChannelParam channelParam(const ApiParams &params) const;
    ApiResult withChannel(const ApiParams &params, const std::function<ApiResult(int row)> &action) const;
    ApiResult setVolume(int row, const ApiParams &params) const;
    ApiResult setAudible(int row, Change change) const;
    ApiResult route(int row, const ApiParams &params, Change change) const;
    ApiResult setBusActive(int mix, Change change) const;
    int masterRow() const;
    static const QList<std::pair<QString, Change>> &variants();
    static bool applied(bool current, Change change);

    ApiAudioTargets m_targets;
};

} // namespace fourclip
