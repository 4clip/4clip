#pragma once

#include "ObsWsRequests.h"

#include <QCoreApplication>
#include <QJsonObject>
#include <QPointer>

namespace fourclip {

class AudioModel;

// Entradas de áudio do OBS = canais do mixer do 4clip (AudioModel). Volume e mudo vão pelo
// modelo, como o fader e o botão M. O OBS aceita volumes que o 4clip não tem (até +26 dB, ou
// mudo por volume 0): ficam limitados a AudioModel::MinDb..MaxDb.
class ObsWsAudioRequests
{
    Q_DECLARE_TR_FUNCTIONS(ObsWsAudioRequests)

public:
    // O inputKind de todas as entradas: "fourclip_audio_channel".
    static QString inputKind();
    // As faixas do OBS para SetInputVolume.
    static constexpr double MaxVolumeMul = 20.0;
    static constexpr double MinVolumeDb = -100.0;
    static constexpr double MaxVolumeDb = 26.0;

    explicit ObsWsAudioRequests(AudioModel *audio);

    void registerIn(ObsWsRequests &table);

    // {inputVolumeMul, inputVolumeDb}
    static QJsonObject volumeFields(double db);
    // {inputName, inputUuid} do canal; vazio se a linha não existe.
    static QJsonObject inputFields(const AudioModel *audio, int row);

private:
    using RowHandler = std::function<ObsWsResult(int row, const ObsWsRequestData &data)>;

    // Acha o canal pelo inputName/inputUuid do pedido e chama `handler` com a linha.
    void addForInput(ObsWsRequests &table, const QString &type, ApiPermission permission, RowHandler handler);
    ObsWsResult list(const ObsWsRequestData &data) const;
    ObsWsResult mute(int row) const;
    ObsWsResult setMute(int row, const ObsWsRequestData &data);
    ObsWsResult toggleMute(int row);
    ObsWsResult volume(int row) const;
    ObsWsResult setVolume(int row, const ObsWsRequestData &data);
    std::optional<ObsWsResult> checkVolume(const ObsWsRequestData &data) const;
    bool isMuted(int row) const;

    QPointer<AudioModel> m_audio;
};

} // namespace fourclip
