#include "ObsStreamSource.h"

#include "Logging.h"
#include "ObsSignalProbe.h"
#include "StreamPlayback.h"
#include "StreamSource.h"
#include "StreamUrl.h"

#include <QElapsedTimer>
#include <QThread>

#include <algorithm>
#include <cstring>

namespace take::ObsStreamSource {

namespace {

// Configuração só do Take dentro da fonte (o ffmpeg_source ignora): o motor lê ao cair o sinal.
constexpr const char *StopsWhenLostKey = "take_stops_when_lost";
// Porta ocupada por outro programa: o endereço espera aqui (o "input" fica vazio) até ela soltar.
constexpr const char *WaitingUrlKey = "take_waiting_url";
constexpr const char *ListenPortKey = "take_listen_port";
constexpr const char *ListenHostKey = "take_listen_host"; // "Escutar em"; vazio = todas
// A libobs solta uma fonte em poucos milissegundos (o listener do SRT confere a cada 100 ms se
// deve parar); passado disso, segue sem esperar e a fonte nova tenta de novo sozinha.
constexpr int ReleaseTimeoutMs = 1500;
constexpr int ReleasePollMs = 10;

QByteArray utf8(const QString &text)
{
    return text.toUtf8();
}

OBSDataAutoRelease settingsFor(const StreamPlayback &playback, bool hardwareDecoding)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_bool(settings, "is_local_file", false);
    obs_data_set_string(settings, "input", utf8(playback.url).constData());
    obs_data_set_string(settings, "input_format", utf8(playback.inputFormat).constData());
    obs_data_set_string(settings, "ffmpeg_options", utf8(playback.ffmpegOptions).constData());
    obs_data_set_int(settings, "reconnect_delay_sec", playback.reconnectDelaySec);
    obs_data_set_int(settings, "buffering_mb", playback.bufferingMb);
    obs_data_set_bool(settings, "hw_decode", hardwareDecoding);
    obs_data_set_bool(settings, "close_when_inactive", false);
    obs_data_set_bool(settings, "restart_on_activate", false);
    obs_data_set_bool(settings, "clear_on_media_end", true); // sem sinal: preto, não o último quadro
    // O ffmpeg_source escreveria o endereço e as opções (com a senha do SRT) no log da libobs.
    obs_data_set_bool(settings, "log_changes", false);
    obs_data_set_bool(settings, StopsWhenLostKey, playback.stopsWhenLost);
    return settings;
}

// Guarda porta e endereço de escuta e, se não der para escutar agora (porta em uso, endereço
// ausente), deixa a fonte parada com o endereço esperando (startIfListenable).
void waitIfNotListenable(obs_data_t *settings, const Input &input, const QString &url)
{
    const StreamSource stream = StreamSource::fromSettings(input.settings);
    const int port = StreamUrl::listenerPort(stream);
    const QString host = StreamUrl::listenerHost(stream);
    obs_data_set_int(settings, ListenPortKey, port);
    obs_data_set_string(settings, ListenHostKey, utf8(host).constData());
    const auto state = port > 0 ? ListenerPortProbe::check(host, port) : ListenerPortProbe::State::Free;
    if (state == ListenerPortProbe::State::Free)
        return;
    qCWarning(lcEngine).noquote() << "Stream" << input.name << "espera" << StreamUrl::redacted(url)
                                  << (state == ListenerPortProbe::State::InUse ? "(porta em uso por outro programa)"
                                                                               : "(endereço ausente neste computador)");
    obs_data_set_string(settings, WaitingUrlKey, utf8(url).constData());
    obs_data_set_string(settings, "input", "");
}

} // namespace

OBSSourceAutoRelease create(const Input &input, bool hardwareDecoding)
{
    const StreamPlayback playback = StreamPlayback::from(input);
    qCInfo(lcEngine).noquote() << "Stream" << input.name << StreamUrl::redacted(playback.url)
                               << (input.secret.isEmpty() ? "sem senha" : "com senha");
    OBSDataAutoRelease settings = settingsFor(playback, hardwareDecoding);
    waitIfNotListenable(settings, input, playback.url);
    OBSSourceAutoRelease source =
        obs_source_create_private("ffmpeg_source", utf8(input.name).constData(), settings);
    if (!source) {
        qCWarning(lcEngine) << "Fonte de stream não criada:" << input.name;
        return source;
    }
    ObsSignalProbe::attach(source);
    return source;
}

bool waitsForPort(obs_source_t *source)
{
    if (!source || std::strcmp(obs_source_get_id(source), "ffmpeg_source") != 0)
        return false;
    OBSDataAutoRelease current = obs_source_get_settings(source);
    return obs_data_get_string(current, WaitingUrlKey)[0] != '\0';
}

ListenerPortProbe::State startIfListenable(obs_source_t *source)
{
    if (!waitsForPort(source))
        return ListenerPortProbe::State::Free;
    OBSDataAutoRelease current = obs_source_get_settings(source);
    const int port = int(obs_data_get_int(current, ListenPortKey));
    const QString host = QString::fromUtf8(obs_data_get_string(current, ListenHostKey));
    const ListenerPortProbe::State state = ListenerPortProbe::check(host, port);
    if (state != ListenerPortProbe::State::Free)
        return state;
    qCInfo(lcEngine).noquote() << "Stream" << obs_source_get_name(source) << "porta" << port << "livre; ligando";
    OBSDataAutoRelease start = obs_data_create();
    obs_data_set_string(start, "input", obs_data_get_string(current, WaitingUrlKey));
    obs_data_set_string(start, WaitingUrlKey, "");
    obs_source_update(source, start);
    return state;
}

void stopIfManual(obs_source_t *source)
{
    if (!source || std::strcmp(obs_source_get_id(source), "ffmpeg_source") != 0)
        return;
    OBSDataAutoRelease current = obs_source_get_settings(source);
    if (!obs_data_get_bool(current, StopsWhenLostKey))
        return;
    qCInfo(lcEngine).noquote() << "Stream" << obs_source_get_name(source) << "caiu; sem reconectar sozinho, parado";
    OBSDataAutoRelease stop = obs_data_create();
    obs_data_set_string(stop, "input", "");
    obs_source_update(source, stop);
}

std::vector<OBSWeakSourceAutoRelease> watch(const std::vector<obs_source_t *> &sources)
{
    std::vector<OBSWeakSourceAutoRelease> watched;
    for (obs_source_t *source : sources) {
        if (source && ObsSignalProbe::frames(source))
            watched.emplace_back(obs_source_get_weak_source(source));
    }
    return watched;
}

void waitUntilReleased(const std::vector<OBSWeakSourceAutoRelease> &watched)
{
    if (watched.empty())
        return;
    const auto released = [&watched] {
        return std::all_of(watched.cbegin(), watched.cend(),
                           [](const OBSWeakSourceAutoRelease &weak) { return obs_weak_source_expired(weak); });
    };
    QElapsedTimer waiting;
    waiting.start();
    while (!released() && waiting.elapsed() < ReleaseTimeoutMs)
        QThread::msleep(ReleasePollMs);
    // A destruição em si (fecha a conexão e a porta). Duas vezes: quem soltou a última referência
    // noutra thread (áudio) pode enfileirar a destruição logo depois da primeira espera.
    obs_wait_for_destroy_queue();
    obs_wait_for_destroy_queue();
    if (!released())
        qCWarning(lcEngine) << "Fonte de stream antiga ainda presa; a nova tenta de novo sozinha";
}

} // namespace take::ObsStreamSource
