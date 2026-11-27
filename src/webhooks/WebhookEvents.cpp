#include "WebhookEvents.h"

#include "EventName.h"

#include <QCoreApplication>
#include <QJsonDocument>

#include <algorithm>
#include <utility>

namespace fourclip::WebhookEvents {

namespace {

const char *const Context = "WebhookEvents";

struct Group
{
    QString key;
    const char *name;
};

// Tabelas de dados (não lógica): grupos e eventos na ordem da tela Novo webhook.
const QList<Group> Groups {
    {QStringLiteral("stream"), QT_TRANSLATE_NOOP("WebhookEvents", "Transmissão")},
    {QStringLiteral("recording"), QT_TRANSLATE_NOOP("WebhookEvents", "Gravação")},
    {QStringLiteral("input"), QT_TRANSLATE_NOOP("WebhookEvents", "Inputs")},
    {QStringLiteral("overlay"), QT_TRANSLATE_NOOP("WebhookEvents", "Overlays")},
    {QStringLiteral("church"), QT_TRANSLATE_NOOP("WebhookEvents", "Igreja")},
    {QStringLiteral("project"), QT_TRANSLATE_NOOP("WebhookEvents", "Projeto")},
    {QStringLiteral("system"), QT_TRANSLATE_NOOP("WebhookEvents", "Sistema")},
};

const char *const NoPluginReason = QT_TRANSLATE_NOOP("WebhookEvents", "Nenhum plugin ativo publica");

WebhookEventInfo event(const char *name, const char *group, const char *label, const char *when, QByteArray example,
    const char *unavailable = nullptr)
{
    return {QLatin1String(name), QLatin1String(group), label, when, std::move(example), unavailable};
}

const QList<WebhookEventInfo> Events {
    event("stream.started", "stream", QT_TRANSLATE_NOOP("WebhookEvents", "Transmissão iniciada"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando você aperta \"Iniciar transmissão\" e a conexão é confirmada."),
        R"({"destinations":["YouTube","Facebook"],"watch_url":"https://www.youtube.com/watch?v=VIDEO_ID","resolution":"1920x1080","fps":30,"bitrate_kbps":6000})"),
    event("stream.stopped", "stream", QT_TRANSLATE_NOOP("WebhookEvents", "Transmissão encerrada"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando a transmissão termina, pelo operador ou por erro."),
        R"({"duration_s":5412})"),
    event("stream.reconnecting", "stream", QT_TRANSLATE_NOOP("WebhookEvents", "Transmissão reconectando"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando a internet cai e o 4clip tenta reconectar."),
        R"({"stalled_destinations":1,"attempt":1})"),
    event("recording.started", "recording", QT_TRANSLATE_NOOP("WebhookEvents", "Gravação iniciada"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando a gravação local começa."),
        R"({"file":"/Users/midia/Movies/4clip/2026-11-15 Evento de domingo.mp4","format":"mp4"})"),
    event("recording.stopped", "recording", QT_TRANSLATE_NOOP("WebhookEvents", "Gravação parada"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando a gravação termina e o arquivo é fechado."),
        R"({"file":"/Users/midia/Movies/4clip/2026-11-15 Evento de domingo.mp4","duration_s":5520,"size_mb":3980})"),
    event("recording.uploaded", "recording", QT_TRANSLATE_NOOP("WebhookEvents", "Gravação enviada para a nuvem"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um arquivo gravado termina de subir para a nuvem e é conferido."),
        R"({"file":"/Users/midia/Movies/4clip/2026-11-15 Evento de domingo.mp4","kind":"program",)"
        R"("preset":"Evento de domingo","size_bytes":3980000000,"size_mb":3980,"provider":"drive",)"
        R"("folder":"Gravações","file_id":"1AbCdEf","link":"https://drive.google.com/file/d/1AbCdEf/view"})"),
    event("recording.upload_failed", "recording", QT_TRANSLATE_NOOP("WebhookEvents", "Falha no envio para a nuvem"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando o envio de um arquivo gravado desiste depois das tentativas automáticas."),
        R"({"file":"/Users/midia/Movies/4clip/2026-11-15 Evento de domingo.mp4","kind":"program",)"
        R"("preset":"Evento de domingo","size_bytes":3980000000,"size_mb":3980,"provider":"s3",)"
        R"("error":"O S3 respondeu 403."})"),
    event("input.program", "input", QT_TRANSLATE_NOOP("WebhookEvents", "Input entrou no ar"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um input vai para o program (Cut, Fade ou atalho)."),
        R"({"input":{"id":4,"number":1,"name":"Câmera Púlpito","type":"camera"},)"
        R"("previous":{"id":7,"number":2,"name":"Câmera Geral","type":"camera"},)"
        R"("transition":"fade","transition_name":"Fade","duration_ms":500})"),
    event("input.preview", "input", QT_TRANSLATE_NOOP("WebhookEvents", "Input no preview"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um input é colocado no preview."),
        R"({"input":{"id":9,"number":5,"name":"Hinário","type":"plugin"}})"),
    event("input.added", "input", QT_TRANSLATE_NOOP("WebhookEvents", "Input adicionado"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um input novo é criado no projeto."),
        R"({"input":{"id":15,"number":12,"name":"Vídeo dos avisos","type":"video"}})"),
    event("input.removed", "input", QT_TRANSLATE_NOOP("WebhookEvents", "Input removido"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um input é excluído do projeto."),
        R"({"input":{"id":11,"number":9,"name":"Vinheta","type":"video"}})"),
    event("input.signal_lost", "input", QT_TRANSLATE_NOOP("WebhookEvents", "Sinal do stream caiu"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um input Stream (SRT, RTMP, HLS) para de receber sinal (nem imagem nem som) por alguns segundos."),
        R"({"input":{"id":12,"number":6,"name":"Congregação Centro · SRT","type":"stream"},"protocol":"srt","reconnecting":true})"),
    event("input.signal_restored", "input", QT_TRANSLATE_NOOP("WebhookEvents", "Sinal do stream voltou"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um input Stream que tinha caído volta a receber sinal."),
        R"({"input":{"id":12,"number":6,"name":"Congregação Centro · SRT","type":"stream"},"downtime_s":42})"),
    event("input.signal_failed", "input", QT_TRANSLATE_NOOP("WebhookEvents", "Porta do stream em uso"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um input Stream não consegue receber: a porta em que ele espera o sinal está em uso por outro programa."),
        R"({"input":{"id":13,"number":7,"name":"Celular · SRT","type":"stream"},"reason":"port_in_use","port":9000})"),
    event("overlay.on", "overlay", QT_TRANSLATE_NOOP("WebhookEvents", "Overlay ligado"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um overlay (1 a 3) entra na tela."),
        R"({"overlay":1,"input":{"id":10,"number":8,"name":"Lower third pregador","type":"title"}})"),
    event("overlay.off", "overlay", QT_TRANSLATE_NOOP("WebhookEvents", "Overlay desligado"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um overlay sai da tela."),
        R"({"overlay":1,"input":{"id":10,"number":8,"name":"Lower third pregador","type":"title"}})"),
    event("preset.loaded", "project", QT_TRANSLATE_NOOP("WebhookEvents", "Preset aberto"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando um preset é carregado."),
        R"({"preset":"Evento de domingo","path":"/Users/midia/Documents/4clip/Evento de domingo.4clip","inputs":14})"),
    event("preset.saved", "project", QT_TRANSLATE_NOOP("WebhookEvents", "Preset salvo"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando o preset é salvo, manual ou automaticamente."),
        R"({"preset":"Evento de domingo","path":"/Users/midia/Documents/4clip/Evento de domingo.4clip","autosave":true})"),
    event("app.started", "system", QT_TRANSLATE_NOOP("WebhookEvents", "4clip aberto"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando o programa termina de iniciar."),
        R"({"version":"0.1.0","machine":"PC-MIDIA"})"),
    event("performance.warning", "system", QT_TRANSLATE_NOOP("WebhookEvents", "Alerta de desempenho"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando quadros começam a ser perdidos ou a CPU passa de 90%."),
        R"({"cpu_percent":93,"gpu_percent":71,"fps":29.1,"render_ms":31.2,"lagged_frames":48})"),
};

// Eventos que plugins publicam (hino do Meu Hinário, Bíblia, Placar). Enquanto nenhum plugin ativo os
// declara, aparecem desligados no grupo deles, com o motivo; o plugin traz rótulo e exemplo.
const QList<WebhookEventInfo> Awaited {
    event("hymn.changed", "church", QT_TRANSLATE_NOOP("WebhookEvents", "Hino ou estrofe mudou"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando o hinário troca de hino ou de estrofe."),
        R"({"presentation":"main","hymnal":"Harpa Cristã","number":15,"title":"[Título do hino]","stanza":2,"stanzas":4,"chorus":false,"text":"[Primeira linha da estrofe]"})", NoPluginReason),
    event("bible.changed", "church", QT_TRANSLATE_NOOP("WebhookEvents", "Versículo mudou"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando a Bíblia mostra outra passagem."),
        R"({"version":"ARA","reference":"João 3:16","text":"[Texto do versículo]"})", NoPluginReason),
    event("scoreboard.changed", "input", QT_TRANSLATE_NOOP("WebhookEvents", "Placar mudou"),
        QT_TRANSLATE_NOOP("WebhookEvents", "Quando os pontos, o período ou os times do placar mudam."),
        R"({"home":"SED","away":"VNV","homePoints":2,"awayPoints":1,"period":"2º tempo","change":"points"})", NoPluginReason),
};

QJsonObject parse(const QByteArray &json)
{
    return QJsonDocument::fromJson(json).object();
}

QString translated(const char *text)
{
    return text ? QCoreApplication::translate(Context, text) : QString();
}

QVariantMap eventMap(const WebhookEventInfo &info)
{
    return {
        {QStringLiteral("name"), info.name},
        {QStringLiteral("label"), translated(info.label)},
        {QStringLiteral("when"), translated(info.when)},
        {QStringLiteral("available"), info.available()},
        {QStringLiteral("reason"), translated(info.unavailableReason)},
    };
}

} // namespace

const QList<WebhookEventInfo> &all()
{
    return Events;
}

const WebhookEventInfo *find(const QString &name)
{
    for (const WebhookEventInfo &info : Events) {
        if (info.name == name)
            return &info;
    }
    return nullptr;
}

bool isKnown(const QString &name)
{
    return find(name) != nullptr;
}

bool isValidName(const QString &name)
{
    return isKnown(name) || (!isReserved(name) && EventName::isValid(name));
}

bool isReserved(const QString &name)
{
    return isKnown(name) || name == TestEvent || name == TriggerEvent;
}

const QList<WebhookEventInfo> &awaited()
{
    return Awaited;
}

QStringList groupKeys()
{
    QStringList keys;
    for (const Group &group : Groups)
        keys.append(group.key);
    return keys;
}

QString groupName(const QString &key)
{
    for (const Group &group : Groups) {
        if (group.key == key)
            return translated(group.name);
    }
    return {};
}

QVariantMap describe(const WebhookEventInfo &info)
{
    return eventMap(info);
}

QJsonObject example(const QString &name)
{
    if (name == TestEvent)
        return parse(R"({"message":"Teste enviado pelo 4clip","webhook":"Painel da igreja"})");
    if (name == TriggerEvent)
        return parse(R"({"input":{"id":4,"number":1,"name":"Câmera Púlpito","type":"camera"},"when":"onAir"})");
    const WebhookEventInfo *info = find(name);
    if (info)
        return parse(info->example);
    const auto awaitedInfo = std::find_if(
        Awaited.cbegin(), Awaited.cend(), [&](const WebhookEventInfo &each) { return each.name == name; });
    return awaitedInfo != Awaited.cend() ? parse(awaitedInfo->example) : QJsonObject();
}

} // namespace fourclip::WebhookEvents
