#include "ProjectSerializer.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaEnum>

#include <optional>

namespace fourclip {
namespace ProjectSerializer {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(ProjectSerializer)
};

QString kindName(InputKind::Value kind)
{
    return QString::fromLatin1(QMetaEnum::fromType<InputKind::Value>().valueToKey(kind));
}

std::optional<InputKind::Value> kindFromName(const QString &name)
{
    bool ok = false;
    const int value = QMetaEnum::fromType<InputKind::Value>().keyToValue(name.toLatin1().constData(), &ok);
    return ok ? std::optional(static_cast<InputKind::Value>(value)) : std::nullopt;
}

// A cor vai no mesmo objeto (colorSpace, colorRange); preset antigo sem ela fica com Rec. 709
// limitada, o que o 4clip sempre usou.
QJsonObject formatToJson(const VideoFormat &format)
{
    QJsonObject json{{QStringLiteral("width"), format.width},
                     {QStringLiteral("height"), format.height},
                     {QStringLiteral("fps"), format.fps}};
    const QVariantMap color = format.color.toMap();
    for (auto it = color.cbegin(); it != color.cend(); ++it)
        json.insert(it.key(), QJsonValue::fromVariant(it.value()));
    return json;
}

VideoFormat formatFromJson(const QJsonObject &json)
{
    VideoFormat format;
    format.width = json.value(QStringLiteral("width")).toInt(format.width);
    format.height = json.value(QStringLiteral("height")).toInt(format.height);
    format.fps = json.value(QStringLiteral("fps")).toDouble(format.fps);
    format.color = VideoColor::fromMap(json.toVariantMap());
    return format;
}

QJsonArray groupsToJson(const QList<Group> &groups)
{
    QJsonArray array;
    for (const Group &group : groups) {
        array.append(QJsonObject{{QStringLiteral("key"), group.key},
                                 {QStringLiteral("label"), group.label},
                                 {QStringLiteral("color"), group.color.name()}});
    }
    return array;
}

QList<Group> groupsFromJson(const QJsonArray &array)
{
    QList<Group> groups;
    for (const QJsonValue &value : array) {
        const QJsonObject json = value.toObject();
        groups.append({json.value(QStringLiteral("key")).toString(), json.value(QStringLiteral("label")).toString(),
                       QColor(json.value(QStringLiteral("color")).toString())});
    }
    return groups;
}

QJsonObject slideToJson(const SlideContent &slide)
{
    return {{QStringLiteral("title"), slide.title},
            {QStringLiteral("body"), slide.body},
            {QStringLiteral("layout"), SlideLayouts::name(slide.layout)}};
}

// Sem "layout" (presets de antes do lower third), vale `missingLayout`.
SlideContent slideFromJson(const QJsonObject &json, SlideLayout missingLayout)
{
    const QJsonValue layout = json.value(QStringLiteral("layout"));
    return {json.value(QStringLiteral("title")).toString(), json.value(QStringLiteral("body")).toString(),
            layout.isString() ? SlideLayouts::fromName(layout.toString()) : missingLayout};
}

QJsonObject inputToJson(const Input &input)
{
    QJsonObject json{
        {QStringLiteral("id"), input.id},
        {QStringLiteral("name"), input.name},
        {QStringLiteral("kind"), kindName(input.kind)},
        {QStringLiteral("detail"), input.detail},
        {QStringLiteral("slide"), slideToJson(input.slide)},
        {QStringLiteral("groups"), QJsonArray::fromStringList(input.groups)},
        {QStringLiteral("muted"), input.muted},
        {QStringLiteral("minimized"), input.minimized},
        {QStringLiteral("settings"), QJsonObject::fromVariantMap(input.settings)},
        {QStringLiteral("image"), QJsonObject::fromVariantMap(input.image.toMap())},
        {QStringLiteral("placement"), QJsonObject::fromVariantMap(input.placement.toMap())},
        {QStringLiteral("audio"), QJsonObject::fromVariantMap(input.audio.toMap())},
        {QStringLiteral("layers"), QJsonArray::fromVariantList(InputLayer::toList(input.layers))},
        {QStringLiteral("triggers"), QJsonArray::fromVariantList(Trigger::toList(input.triggers))},
    };
    // Só quando o input tem transição própria: sem a chave, usa a padrão.
    if (input.transition)
        json.insert(QStringLiteral("transition"), QJsonObject::fromVariantMap(input.transition->toMap()));
    return json;
}

std::optional<Input> inputFromJson(const QJsonObject &json)
{
    const auto kind = kindFromName(json.value(QStringLiteral("kind")).toString());
    if (!kind)
        return std::nullopt;

    Input input;
    input.id = json.value(QStringLiteral("id")).toInt(NoInput);
    input.name = json.value(QStringLiteral("name")).toString();
    input.kind = *kind;
    input.detail = json.value(QStringLiteral("detail")).toString();
    const SlideLayout oldLayout =
        input.kind == InputKind::Title ? SlideLayouts::guessFromDetail(input.detail) : SlideLayout::FullScreen;
    input.slide = slideFromJson(json.value(QStringLiteral("slide")).toObject(), oldLayout);
    input.groups = json.value(QStringLiteral("groups")).toVariant().toStringList();
    input.muted = json.value(QStringLiteral("muted")).toBool();
    input.minimized = json.value(QStringLiteral("minimized")).toBool(); // ausente: cartão normal
    input.settings = json.value(QStringLiteral("settings")).toObject().toVariantMap();
    input.image = ImageAdjust::fromMap(json.value(QStringLiteral("image")).toObject().toVariantMap());
    input.placement = Placement::fromMap(json.value(QStringLiteral("placement")).toObject().toVariantMap());
    // Preset de antes do "Sempre ligado" (sem audioMode): o padrão do tipo.
    input.audio = InputAudio::fromMap(json.value(QStringLiteral("audio")).toObject().toVariantMap(),
                                      InputAudio::defaultModeFor(input.kind));
    input.layers = InputLayer::fromList(json.value(QStringLiteral("layers")).toArray().toVariantList());
    input.triggers = Trigger::fromList(json.value(QStringLiteral("triggers")).toArray().toVariantList());
    input.transition = Transitions::optionalFromMap(json.value(QStringLiteral("transition")).toObject().toVariantMap());
    return input;
}

QJsonArray audioToJson(const QList<AudioChannel> &channels)
{
    QJsonArray array;
    for (const AudioChannel &channel : channels) {
        array.append(QJsonObject{{QStringLiteral("id"), channel.id},
                                 {QStringLiteral("name"), channel.name},
                                 {QStringLiteral("volumeDb"), channel.volumeDb},
                                 {QStringLiteral("muted"), channel.muted},
                                 {QStringLiteral("mixes"), QJsonArray::fromStringList(AudioMixes::letters(channel.mixes))},
                                 {QStringLiteral("device"), channel.device},
                                 {QStringLiteral("master"), channel.master}});
    }
    return array;
}

// "mixes": ["M", "A"]. Preset antigo (sem "mixes"): o canal ia só para o Master; os buses A/B
// marcados nele continuam marcados (e só valem quando o bus for ativado).
AudioMixes::Mask channelMixes(const QJsonObject &json)
{
    const QJsonValue mixes = json.value(QStringLiteral("mixes"));
    if (mixes.isArray()) {
        QStringList letters;
        for (const QJsonValue &each : mixes.toArray())
            letters.append(each.toString());
        return AudioMixes::fromLetters(letters);
    }
    AudioMixes::Mask mask = AudioMixes::MasterOnly;
    if (json.value(QStringLiteral("busA")).toBool())
        mask |= AudioMixes::bit(AudioMixes::FirstBus);
    if (json.value(QStringLiteral("busB")).toBool())
        mask |= AudioMixes::bit(AudioMixes::FirstBus + 1);
    return mask;
}

QList<AudioChannel> audioFromJson(const QJsonArray &array)
{
    QList<AudioChannel> channels;
    for (const QJsonValue &value : array) {
        const QJsonObject json = value.toObject();
        AudioChannel channel;
        channel.id = json.value(QStringLiteral("id")).toInt(NoAudioChannel);
        channel.name = json.value(QStringLiteral("name")).toString();
        channel.volumeDb = json.value(QStringLiteral("volumeDb")).toDouble();
        channel.muted = json.value(QStringLiteral("muted")).toBool();
        channel.mixes = channelMixes(json);
        channel.device = json.value(QStringLiteral("device")).toString();
        channel.master = json.value(QStringLiteral("master")).toBool();
        channels.append(channel);
    }
    // Preset antigo (sem "id"): cada canal ganha um ao abrir, na ordem das faixas.
    AudioChannels::assignMissingIds(channels);
    return channels;
}

QJsonArray overlaysToJson(const Project &project)
{
    QJsonArray array;
    for (InputId input : project.overlays)
        array.append(input);
    return array;
}

void readOverlays(const QJsonArray &array, Project *project)
{
    for (int slot = 0; slot < OverlayChannelCount && slot < array.size(); ++slot)
        project->overlays[std::size_t(slot)] = array.at(slot).toInt(NoInput);
}

void readInputs(const QJsonArray &array, Project *project, QStringList *warnings)
{
    for (const QJsonValue &value : array) {
        const QJsonObject json = value.toObject();
        if (const auto input = inputFromJson(json)) {
            project->inputs.append(*input);
        } else if (warnings) {
            warnings->append(Text::tr("O input \"%1\" é de um tipo que este 4clip não conhece e ficou de fora.")
                                 .arg(json.value(QStringLiteral("name")).toString()));
        }
    }
}

// Partes opcionais (PresetParts): "parts" lista as que o arquivo guarda, e só elas são gravadas.
// A chave de cada parte é o próprio nome dela ("streaming", "shortcuts", "outputs").
void writeParts(const Project &project, QJsonObject *root)
{
    const PresetParts &parts = project.parts;
    root->insert(QStringLiteral("parts"), QJsonArray::fromStringList(parts.names()));
    if (parts.streaming)
        root->insert(PresetParts::StreamingName, QJsonObject::fromVariantMap(project.streaming.toMap()));
    if (parts.shortcuts)
        root->insert(PresetParts::ShortcutsName, QJsonArray::fromVariantList(Shortcut::toList(project.shortcuts)));
    if (parts.outputs)
        root->insert(PresetParts::OutputsName, QJsonObject::fromVariantMap(project.outputs.toMap()));
}

// Preset sem "parts" (gravado antes dele) guarda tudo.
PresetParts partsFromJson(const QJsonObject &root)
{
    const QJsonValue parts = root.value(QStringLiteral("parts"));
    return parts.isArray() ? PresetParts::fromNames(parts.toVariant().toStringList()) : PresetParts{};
}

// Parte de fora fica com o padrão, mesmo que o arquivo traga a chave (editado à mão).
void readParts(const QJsonObject &root, Project *project)
{
    project->parts = partsFromJson(root);
    if (project->parts.streaming)
        project->streaming = StreamSettings::fromMap(root.value(PresetParts::StreamingName).toObject().toVariantMap());
    if (project->parts.shortcuts)
        project->shortcuts = Shortcut::fromList(root.value(PresetParts::ShortcutsName).toArray().toVariantList(), true);
    if (project->parts.outputs)
        project->outputs = OutputSettings::fromMap(root.value(PresetParts::OutputsName).toObject().toVariantMap());
}

} // namespace

std::optional<int> formatVersion(const QJsonObject &root)
{
    for (const char *key : {FormatKey, LegacyFormatKey}) {
        if (root.contains(QLatin1String(key)))
            return root.value(QLatin1String(key)).toInt();
    }
    return std::nullopt;
}

QByteArray toJson(const Project &project)
{
    QJsonArray inputs;
    for (const Input &input : project.inputs)
        inputs.append(inputToJson(input));

    QJsonObject root{
        {QLatin1String(FormatKey), CurrentVersion},
        {QStringLiteral("name"), project.name},
        {QStringLiteral("description"), project.description},
        {QStringLiteral("format"), formatToJson(project.format)},
        {QStringLiteral("videoProcessing"), QJsonObject::fromVariantMap(project.processing.toMap())},
        {QStringLiteral("groups"), groupsToJson(project.groups)},
        {QStringLiteral("inputs"), inputs},
        {QStringLiteral("audio"), audioToJson(project.audioChannels)},
        {QStringLiteral("audioSettings"), QJsonObject::fromVariantMap(project.audio.toMap())},
        {QStringLiteral("recording"), QJsonObject::fromVariantMap(project.recording.toMap())},
        {QStringLiteral("rundown"), QJsonObject::fromVariantMap(project.rundown.toMap())},
        {QStringLiteral("playlist"), QJsonObject::fromVariantMap(project.playlist.toMap())},
        {QStringLiteral("smartTabs"), project.smartTabs},
        {QStringLiteral("layout"), QJsonObject::fromVariantMap(project.layout.toMap())},
        {QStringLiteral("transitions"), QJsonArray::fromVariantList(TransitionButtonList::toList(project.transitions))},
        {QStringLiteral("program"), project.program},
        {QStringLiteral("preview"), project.preview},
        {QStringLiteral("overlays"), overlaysToJson(project)},
    };
    writeParts(project, &root);
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool fromJson(const QByteArray &json, Project *project, QString *error, QStringList *warnings)
{
    QJsonParseError parse;
    const QJsonDocument document = QJsonDocument::fromJson(json, &parse);
    const QJsonObject root = document.object();
    const std::optional<int> version = formatVersion(root);
    if (parse.error != QJsonParseError::NoError || !version) {
        *error = Text::tr("Este arquivo não é um preset do 4clip.");
        return false;
    }
    if (*version > CurrentVersion) {
        *error = Text::tr("Este preset foi salvo numa versão mais nova do 4clip. Atualize o 4clip para abri-lo.");
        return false;
    }

    Project result;
    result.name = root.value(QStringLiteral("name")).toString();
    result.description = root.value(QStringLiteral("description")).toString();
    result.format = formatFromJson(root.value(QStringLiteral("format")).toObject());
    result.processing =
        VideoProcessing::fromMap(root.value(QStringLiteral("videoProcessing")).toObject().toVariantMap());
    result.groups = groupsFromJson(root.value(QStringLiteral("groups")).toArray());
    readInputs(root.value(QStringLiteral("inputs")).toArray(), &result, warnings);
    result.audioChannels = audioFromJson(root.value(QStringLiteral("audio")).toArray());
    result.audio = AudioSettings::fromMap(root.value(QStringLiteral("audioSettings")).toObject().toVariantMap());
    result.recording = RecordingSettings::fromMap(root.value(QStringLiteral("recording")).toObject().toVariantMap());
    result.recording.multiCorder.keepOnly(result.inputs); // ISO de input que não abriu sai da lista
    result.rundown = Rundown::fromMap(root.value(QStringLiteral("rundown")).toObject().toVariantMap());
    // Preset antigo (sem "playlist" nem "smartTabs"): Playlist vazia e abas inteligentes desligadas.
    result.playlist = Playlist::fromMap(root.value(QStringLiteral("playlist")).toObject().toVariantMap());
    result.smartTabs = root.value(QStringLiteral("smartTabs")).toBool();
    result.layout = WorkspaceLayout::fromMap(root.value(QStringLiteral("layout")).toObject().toVariantMap());
    readParts(root, &result);
    // Preset antigo (sem "transitions"): os botões de fábrica.
    result.transitions = TransitionButtonList::fromList(root.value(QStringLiteral("transitions")).toArray().toVariantList());
    result.program = root.value(QStringLiteral("program")).toInt(NoInput);
    result.preview = root.value(QStringLiteral("preview")).toInt(NoInput);
    readOverlays(root.value(QStringLiteral("overlays")).toArray(), &result);
    *project = result;
    return true;
}

} // namespace ProjectSerializer
} // namespace fourclip
