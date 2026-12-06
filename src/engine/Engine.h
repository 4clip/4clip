#pragma once

#include "AudioInputDevice.h"
#include "BrowserSource.h"
#include "Input.h"
#include "InputSignal.h"
#include "FormatMeasurement.h"
#include "FrameFit.h"
#include "NdiSourceInfo.h"
#include "PageInput.h"
#include "Project.h"
#include "RuntimeState.h"
#include "Transition.h"

#include <QImage>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QSize>
#include <QString>
#include <QWindow>

namespace fourclip {

// O que uma superfície de vídeo mostra.
struct DisplayTarget
{
    enum class Kind {
        Preview, // o input em preview
        Program, // a saída final: program + overlays + FTB
        Input,   // um input específico (miniaturas, multiview)
        Draft,   // a prévia do rascunho do diálogo "Adicionar input" (setDraftPreview)
    };

    Kind kind = Kind::Program;
    InputId input = NoInput;

    bool operator==(const DisplayTarget &) const = default;
};

// Dispositivo que um input pode usar (câmera, tela). `id` vai nas configurações do input.
struct DeviceInfo
{
    QString id;
    QString name;

    bool operator==(const DeviceInfo &) const = default;
};

// Um destino pronto para transmitir: servidor, chave e qualidade já resolvidos.
struct StreamTarget
{
    QString name;   // para mensagens ("YouTube")
    QString server; // rtmp:// ou rtmps://
    QString key;
    int width = 1920;
    int height = 1080;
    int videoKbps = 6000;
    int audioKbps = 160;
    int audioMix = AudioMixes::Master; // mixagem que vai ao ar (Master ou bus A–E)
    bool hardwareEncoder = true;
    bool reconnect = true;
};

// Gravação pronta para o motor: arquivo, codec e divisão já resolvidos.
struct RecordingTarget
{
    enum class Codec { H264, Hevc, ProRes };

    QString path;        // primeiro arquivo
    QString folder;
    QString namePattern; // para as partes seguintes: {data} e {hora} ainda por trocar
    QString extension;   // "mp4" | "mov"
    Codec codec = Codec::H264;
    int videoKbps = 12000;
    int audioKbps = 160;
    int audioMix = AudioMixes::Master; // mixagem gravada (Master ou bus A–E)
    int splitSeconds = 0;   // 0 = não divide por tempo
    int splitMegabytes = 0; // 0 = não divide por tamanho
};

// Codec e taxas de um arquivo que o motor grava (ISO do MultiCorder, replay).
struct OutputEncoding
{
    RecordingTarget::Codec codec = RecordingTarget::Codec::H264;
    int videoKbps = 12000;
    int audioKbps = 160;
    int audioMix = AudioMixes::Master; // mixagem do som (Master ou bus A–E)

    bool operator==(const OutputEncoding &) const = default;
};

// Teste de desempenho: os formatos, na ordem, cada um por cerca de `secondsPerFormat`, com o
// encoder da gravação (o mesmo codec e taxa).
struct PerformanceTestRequest
{
    QList<VideoFormat> formats;
    int secondsPerFormat = 7;
    OutputEncoding encoding;
};

// Um arquivo do MultiCorder. Picture: a imagem limpa de um input (com as camadas dele, sem
// transições, overlays nem FTB) e o som do program. AudioOnly: só o som do próprio input em WAV
// (veja startIsoRecording).
struct IsoTarget
{
    InputId input = NoInput;
    QString path;
    IsoContent content = IsoContent::Picture;
};

// Mídia que toca dentro de um input (vídeo, áudio, item de lista).
enum class MediaState { None, Playing, Paused, Stopped, Ended };
enum class MediaCommand { PlayPause, Restart, Stop };

// Saúde das saídas ao vivo, medida pelo motor uma vez por segundo.
struct OutputStats
{
    double streamKbps = 0.0;    // taxa de envio somada dos destinos no ar
    long long droppedFrames = 0; // quadros que não saíram (rede/encoder), desde o início
    long long totalFrames = 0;
    long long laggedFrames = 0; // quadros que o render não conseguiu fazer a tempo
    // Destinos no ar que não enviaram nada desde a última amostra ou estão reconectando.
    // Com vários destinos, a soma da taxa esconde um que caiu.
    int stalledTargets = 0;
};

// Nível de áudio de um input: pico em dBFS (AudioVolume::MinDb a 0), depois do ganho e dos
// filtros da aba Áudio. O mudo do input continua medindo (como os canais do mixer: a interface
// esmaece); som calado por configuração ("Áudio da página" desligado) não conta.
// hasAudio: o input tem agora alguma fonte com som.
struct InputAudioLevel
{
    InputId input = NoInput;
    double leftDb = AudioVolume::MinDb;
    double rightDb = AudioVolume::MinDb;
    bool hasAudio = false;

    bool operator==(const InputAudioLevel &) const = default;
};

// Saídas externas que o próprio motor produz, sem janela do 4clip.
enum class EngineOutputKind {
    Ndi,           // NDI na rede
    Sdi,           // placa SDI/HDMI
    VirtualCamera, // câmera virtual (Zoom, Meet)
};

struct EngineOutputRequest
{
    EngineOutputKind kind = EngineOutputKind::Ndi;
    DisplayTarget source; // Program, Preview ou um input
    // Como aparece para os outros. No NDI é o nome do sender na rede, sem o nome do computador
    // ("4clip 3"): o próprio NDI acrescenta ("ESTUDIO (4clip 3)"). Na câmera virtual, o nome dela.
    QString name;

    bool operator==(const EngineOutputRequest &other) const
    {
        return kind == other.kind && source.kind == other.source.kind && source.input == other.source.input
               && name == other.name;
    }
};

using DisplayId = int;
inline constexpr DisplayId NoDisplay = 0;

// Chave de uma miniatura: o id do input, ou uma das chaves especiais abaixo.
inline constexpr int ProgramThumbnailKey = -100;
inline constexpr int PreviewThumbnailKey = -101;
inline constexpr int DraftThumbnailKey = -102;

inline int thumbnailKey(const DisplayTarget &target)
{
    switch (target.kind) {
    case DisplayTarget::Kind::Program: return ProgramThumbnailKey;
    case DisplayTarget::Kind::Preview: return PreviewThumbnailKey;
    case DisplayTarget::Kind::Input: return target.input;
    case DisplayTarget::Kind::Draft: return DraftThumbnailKey;
    }
    return ProgramThumbnailKey;
}

// Interface do motor de vídeo e áudio.
//
// Os controladores decidem o estado do switcher; o motor só executa os comandos
// e informa progresso, estatísticas, níveis e o estado real das saídas. Nenhuma
// regra de negócio mora aqui, para que trocar o motor não mude o comportamento do app.
//
// Implementações: SimulatedEngine, ObsEngine (libobs) e FakeEngine (testes).
class Engine : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;
    ~Engine() override = default;

    virtual QString name() const = 0;

    // Recria fontes, cenas e canais a partir do projeto aberto.
    virtual void loadProject(const Project &project) = 0;

    // Troca resolução e FPS com o projeto aberto, sem reabrir: as cenas continuam as mesmas
    // (o que está no ar continua no ar) e as fontes dos `inputs` são refeitas no tamanho novo
    // (mídias recomeçam). O formato que ficou valendo chega por videoFormatChanged: o pedido,
    // ou o anterior se o motor recusou (motivo em errorOccurred). loadProject também avisa por
    // ele quando recusa o formato do projeto. Só a cor (VideoFormat::color) mudando refaz o
    // vídeo, mas não as fontes (as mídias continuam). Nos dois casos o replay ligado recomeça e
    // perde o trecho que tinha guardado.
    virtual void setVideoFormat(const VideoFormat &format, const QList<Input> &inputs)
    {
        Q_UNUSED(inputs)
        emit videoFormatChanged(format);
    }

    // Processamento do vídeo com o projeto aberto (redimensionamento, decodificação por hardware).
    // As cenas continuam as mesmas; o filtro troca sem recriar fontes e só os inputs que leem o
    // que mudou são refeitos (VideoProcessing::needsNewSource: vídeos e listas recomeçam). O que
    // ficou valendo chega por videoProcessingChanged: o pedido, ou o anterior se o motor recusou
    // (motivo em errorOccurred). loadProject aplica o do projeto.
    virtual void setVideoProcessing(const VideoProcessing &processing, const QList<Input> &inputs)
    {
        Q_UNUSED(inputs)
        emit videoProcessingChanged(processing);
    }

    // Nome da placa de vídeo que o motor usa ("Apple M2 Pro"), para o operador saber onde o
    // vídeo é feito. Vazio quando o motor não sabe.
    virtual QString gpuName() const { return {}; }

    // Inputs criados, alterados ou removidos com o projeto aberto. Em updateInput o mesmo
    // input continua valendo onde já estava (program, preview, overlays).
    virtual void addInput(const Input &input) = 0;
    virtual void updateInput(const Input &input) = 0;
    virtual void removeInput(InputId input) = 0;

    // Abas do painel de propriedades. Aplicadas ao vivo, sem recriar a fonte (uma câmera no
    // ar não pisca). loadProject, addInput e updateInput já aplicam o que vem no Input; estes
    // comandos são para quando só a aba mudou.
    virtual void setInputImage(InputId input, const ImageAdjust &image)
    {
        Q_UNUSED(input)
        Q_UNUSED(image)
    }
    virtual void setInputPlacement(InputId input, const Placement &placement)
    {
        Q_UNUSED(input)
        Q_UNUSED(placement)
    }
    // Enquadramento da fonte no quadro do input (FrameFits: Câmera, Tela, Vídeo, Stream).
    virtual void setInputFrameFit(InputId input, FrameFit fit)
    {
        Q_UNUSED(input)
        Q_UNUSED(fit)
    }
    // Aba Áudio, volume da faixa (somado ao ganho) e quando o som sai. `mode` AlwaysOn (só quando
    // supportsAlwaysOnInputAudio): o som das fontes do input sai no Master mesmo fora do program e
    // dos overlays, sem imagem e sem somar duas vezes quando o input também está no ar; a mídia não
    // toca sozinha ao abrir (só pelo ▶); ao entrar no ar, a parada começa do início e a que já toca
    // segue de onde está; ao sair do ar, para. FollowVideo: o som de sempre, só com o input no
    // program ou num overlay. loadProject e addInput já aplicam o modo do Input.
    virtual void setInputAudio(InputId input, const InputAudio &audio)
    {
        Q_UNUSED(input)
        Q_UNUSED(audio)
    }
    // Mudo do input (♪ do cartão): cala todas as fontes com som do input, onde ele estiver.
    // Vale junto com o que já cala uma fonte (a página do Navegador sem "Áudio da página").
    virtual void setInputMuted(InputId input, bool muted)
    {
        Q_UNUSED(input)
        Q_UNUSED(muted)
    }
    // Input Stream: "Receber o áudio do stream". Desligado, cala só o som da fonte, sem reconectar
    // (o sinal continua medido). Vale junto com o mudo do input; a fonte criada ou refeita já
    // segue o "receiveAudio" das settings.
    virtual void setInputStreamAudio(InputId input, bool receive)
    {
        Q_UNUSED(input)
        Q_UNUSED(receive)
    }
    virtual void setInputLayers(InputId input, const QList<InputLayer> &layers)
    {
        Q_UNUSED(input)
        Q_UNUSED(layers)
    }

    // Sequências (Lista/Playlist, Slides): avança (+1) ou volta (-1) um item. A posição
    // real chega por sequencePositionChanged (inclusive quando a lista avança sozinha).
    virtual void stepSequence(InputId input, int delta)
    {
        Q_UNUSED(input)
        Q_UNUSED(delta)
    }

    // Input de plugin: o quadro (arquivo de imagem 16:9, com alfa) que ele mostra agora. Troca
    // a imagem na mesma fonte, sem recriar a cena (o input no ar não pisca). Vazio = transparente.
    virtual void setInputFrame(InputId input, const QString &imageFile)
    {
        Q_UNUSED(input)
        Q_UNUSED(imageFile)
    }
    // Input de plugin: o quadro já desenhado em memória (com alfa), como setInputFrame mas sem
    // PNG no meio: nada de gravar no disco na thread da interface nem de ler o arquivo na thread
    // de vídeo. Só nos motores com supportsFrameImages; nos outros o plugin grava o arquivo e usa
    // setInputFrame. Imagem nula = transparente.
    virtual void setInputFrameImage(InputId input, const QImage &image)
    {
        Q_UNUSED(input)
        Q_UNUSED(image)
    }
    virtual bool supportsFrameImages() const { return false; }

    // Input de plugin: uma página web (fonte web local do plugin, WebPage do PluginHost) no lugar
    // do quadro, pelo mesmo caminho do input Navegador. Lembrada por input e reaplicada quando a
    // cena é refeita; página vazia volta ao quadro (setInputFrame). Só nos motores com
    // supportsWebPages; nos outros o plugin continua mandando quadros.
    virtual void setInputWebPage(InputId input, const BrowserSource &page)
    {
        Q_UNUSED(input)
        Q_UNUSED(page)
    }
    virtual bool supportsWebPages() const { return false; }
    // O motor toca o som de um input fora do program ("Sempre ligado", ver setInputAudio).
    virtual bool supportsAlwaysOnInputAudio() const { return false; }
    // Input Navegador: recarrega a página (sem cache), sem recriar a fonte (o input no ar não
    // pisca para o preto). Sem efeito em outros tipos.
    virtual void reloadBrowser(InputId input) { Q_UNUSED(input) }

    // "Permitir interação" do Navegador: mouse e teclado do operador na página de um input
    // (`page` Kind::Input) ou da prévia do "Adicionar input" (Kind::Draft). A posição é a fração
    // do quadro do input (PagePointer); o motor a leva até o pixel da página, pela posição e
    // tamanho dela no quadro (aba Posição, página de outra proporção). O zoom da página é CSS:
    // o próprio navegador o resolve. Fora da página (dentro do quadro), apertar e rolar são
    // ignorados; soltar vale, para o botão não ficar preso. Teclas só chegam com o foco
    // (browserFocus). `delta` da roda em pixels (120 = um dente). Quem decide se a página aceita,
    // e o que fazer fora do quadro, é o BrowserInteractionController; fontes que não são página
    // ignoram tudo.
    virtual void browserMouseMove(const DisplayTarget &page, const PagePointer &pointer)
    {
        Q_UNUSED(page)
        Q_UNUSED(pointer)
    }
    virtual void browserMouseLeave(const DisplayTarget &page) { Q_UNUSED(page) }
    virtual void browserMouseClick(const DisplayTarget &page, const PagePointer &pointer, const PageClick &click)
    {
        Q_UNUSED(page)
        Q_UNUSED(pointer)
        Q_UNUSED(click)
    }
    virtual void browserMouseWheel(const DisplayTarget &page, const PagePointer &pointer, QPoint delta)
    {
        Q_UNUSED(page)
        Q_UNUSED(pointer)
        Q_UNUSED(delta)
    }
    virtual void browserKey(const DisplayTarget &page, const PageKey &key)
    {
        Q_UNUSED(page)
        Q_UNUSED(key)
    }
    virtual void browserFocus(const DisplayTarget &page, bool focused)
    {
        Q_UNUSED(page)
        Q_UNUSED(focused)
    }

    // Mídia do input (vídeo, lista): tocar/pausar, recomeçar, parar e ir para um ponto. O estado
    // real chega por mediaStatusChanged (também quando a mídia avança sozinha). `input` =
    // DraftThumbnailKey age só na mídia da prévia do "Adicionar input" (setDraftPreview), nunca
    // num input do projeto. Id sem mídia: nada acontece.
    virtual void mediaCommand(InputId input, MediaCommand command)
    {
        Q_UNUSED(input)
        Q_UNUSED(command)
    }
    virtual void seekMedia(InputId input, int positionMs)
    {
        Q_UNUSED(input)
        Q_UNUSED(positionMs)
    }
    // "Repetir" de um input Vídeo, na mesma fonte: o vídeo segue de onde está (no ar, não pisca
    // nem recomeça); ligado, volta ao início ao chegar no fim; desligado, termina (Ended). Outros
    // tipos: nada (a repetição da Lista é da sequência e só muda ao refazer a fonte).
    virtual void setMediaLooping(InputId input, bool looping)
    {
        Q_UNUSED(input)
        Q_UNUSED(looping)
    }

    // Dispositivos disponíveis para um tipo de input (câmeras, telas). Vazio se não se aplica.
    // Lê o sistema na hora: para câmeras, prefira scanCameras (no Windows, enumerar o DirectShow
    // leva centenas de ms).
    virtual QList<DeviceInfo> devices(InputKind::Value kind) const
    {
        Q_UNUSED(kind)
        return {};
    }
    // Lê de novo as câmeras do sistema. A lista chega por camerasScanned, sempre pela fila do Qt
    // (depois de scanCameras voltar); o motor pode ler fora da thread da interface. Pedidos
    // durante uma leitura: chega ao menos a lista da última. Padrão: devices(Camera), na fila.
    virtual void scanCameras()
    {
        QMetaObject::invokeMethod(
            this, [this] { emit camerasScanned(devices(InputKind::Camera)); }, Qt::QueuedConnection);
    }
    // Resoluções (ids de CameraResolution::known, sem a automática) que a câmera `device` aceita.
    // "default" é a câmera padrão do sistema. Vazio: não se sabe (a câmera fica na automática).
    // O motor pode responder com o que guardou da última scanCameras (o aparelho não muda).
    virtual QStringList cameraResolutions(const QString &device) const
    {
        Q_UNUSED(device)
        return {};
    }

    virtual void setPreviewSource(InputId input) = 0;
    virtual void setProgramSource(InputId input) = 0;

    // Transição automática do preview para o program, como `spec` pede (tipo, duração, direção
    // do Wipe, vídeo/ponto de corte/trilha do Stinger). Emite transitionProgress durante e
    // transitionFinished() ao terminar. Cut (ou duração 0) troca na hora: progresso 1 e fim.
    // Stinger: a duração efetiva vem do vídeo; o program troca no ponto de corte; o fim é o
    // fim do vídeo. spec.durationMs só vale se ele cair para Fade.
    // O motor não decide regra: o controlador já trocou stinger sem vídeo (ou com o arquivo
    // sumido) por Fade. Se mesmo assim o motor não conseguir rodar o tipo pedido (o vídeo não
    // abriu), roda Fade com spec.durationMs e emite transitionFallback(motivo): nunca tela
    // preta, e transitionFinished() chega do mesmo jeito.
    virtual void startTransition(const TransitionSpec &spec) = 0;
    // Stingers que o preset aberto usa (botões e transições próprias dos inputs), sem repetidos.
    // O motor abre o vídeo (e a trilha) de cada um em segundo plano, para o primeiro uso não
    // esperar a abertura, e solta os que pré-carregou antes e saíram da lista (menos o que está
    // no ar). Não bloqueia nem muda o que está no ar; um vídeo que não abre fica para a queda
    // para Fade do startTransition. Quem decide a lista é o StingerPreload; lista vazia solta tudo.
    virtual void preloadStingers(const QList<StingerSettings> &stingers) { Q_UNUSED(stingers) }
    // Posição manual da T-bar (0 a 1) com a transição `spec` (a mesma em toda a transição).
    // Quem encerra a transição manual é o SwitcherController.
    virtual void setTransitionPosition(const TransitionSpec &spec, double position) = 0;

    // slot de 0 a OverlayChannelCount-1; NoInput limpa o overlay.
    virtual void setOverlay(int slot, InputId input) = 0;
    virtual void setFadeToBlack(bool on) = 0;

    // Pedidos. O estado real chega por recordingStateChanged/streamingStateChanged,
    // porque iniciar uma saída pode falhar (disco cheio, chave inválida, sem internet).
    // Grava no destino de setRecordingTarget (o último recebido).
    virtual void setRecording(bool on) = 0;
    virtual void setRecordingTarget(const RecordingTarget &target) { Q_UNUSED(target) }
    // Transmite para os destinos de setStreamTargets (todos juntos). Ligar sem destinos falha.
    virtual void setStreaming(bool on) = 0;
    virtual void setStreamTargets(const QList<StreamTarget> &targets) { Q_UNUSED(targets) }

    // Canais do mixer, pelo id (AudioChannel::id), nunca pelo índice da faixa.
    virtual void setAudioVolume(AudioChannelId channel, double db) = 0;
    virtual void setAudioMuted(AudioChannelId channel, bool muted) = 0;
    // Canal novo depois de loadProject, já com volume, mudo e roteamento (`mixes` já é o que
    // vale: o AudioRouting manda de novo se mudar). Id que já existe é ignorado.
    virtual void addAudioChannel(const AudioChannel &channel) { Q_UNUSED(channel) }
    // Nome ou aparelho mudou: o motor refaz a fonte do canal (o som dele corta por um instante).
    // Também serve para recriar a fonte de um aparelho que voltou. Id desconhecido é ignorado.
    virtual void updateAudioChannel(const AudioChannel &channel) { Q_UNUSED(channel) }
    // Tira o canal das mixagens e solta a fonte. Id desconhecido é ignorado.
    virtual void removeAudioChannel(AudioChannelId channel) { Q_UNUSED(channel) }
    // Aparelhos de entrada de som do computador agora (o sistema não avisa quando um sai).
    virtual QList<AudioInputDevice> audioInputDevices() const { return {}; }
    // Escuta de aparelhos fora de qualquer mixagem, para o operador achar o aparelho certo
    // falando nele: nada do que é escutado vai para o Master, os buses ou o monitoramento.
    // Emite deviceProbeLevels cerca de 10 vezes por segundo. Um pedido novo troca a lista;
    // stopDeviceProbe solta todas as fontes. No máximo MaxProbedDevices aparelhos.
    static constexpr int MaxProbedDevices = 6;
    virtual void startDeviceProbe(const QStringList &devices) { Q_UNUSED(devices) }
    virtual void stopDeviceProbe() {}

    // MultiCorder: um arquivo por input, todos começando juntos. O estado real chega por
    // isoRecordingStateChanged (true quando ao menos um arquivo começou; false quando todos
    // pararam). Um input que não pôde gravar (ou parou no meio) vem em isoRecordingFailed, sem
    // derrubar os outros. removeInput de um input gravando fecha o arquivo dele (failed com o
    // motivo); loadProject fecha todos (os arquivos são das cenas do preset anterior).
    // AudioOnly grava só o som do input: a fonte de mídia dele, depois dos filtros da aba Áudio,
    // sem o volume e sem o mudo (material bruto, como a imagem ISO, que não depende do que está
    // no ar); WAV PCM 24 bits estéreo na taxa do motor, sem imagem; silêncio onde a fonte não
    // toca, para o arquivo ficar no tempo dos outros ISOs. Input sem fonte de mídia vem em
    // isoRecordingFailed. updateInput de um input gravando WAV continua o mesmo arquivo.
    virtual void startIsoRecording(const QList<IsoTarget> &targets, const OutputEncoding &encoding)
    {
        Q_UNUSED(targets)
        Q_UNUSED(encoding)
        emit isoRecordingStateChanged(false);
    }
    virtual void stopIsoRecording() {}

    // Replay: guarda os últimos `seconds` do program (vídeo e som) na memória, até ser
    // desligado. Estado real por replayBufferStateChanged; se ele cair sozinho, o motivo vai
    // para errorOccurred. saveReplay grava o que está guardado em `path` (pasta e nome já
    // livres) e avisa por replaySaved (caminho final) ou replayFailed; um save de cada vez (o
    // segundo antes do aviso do primeiro é recusado). Trocar o formato de vídeo não é travado
    // pelo replay: o motor o para, troca e religa (os segundos guardados se perdem).
    virtual void startReplayBuffer(int seconds, const OutputEncoding &encoding)
    {
        Q_UNUSED(seconds)
        Q_UNUSED(encoding)
        emit replayBufferStateChanged(false);
    }
    virtual void stopReplayBuffer() {}
    virtual void saveReplay(const QString &path)
    {
        Q_UNUSED(path)
        emit replayFailed(tr("Este motor não guarda replay."));
    }

    // Teste de desempenho: renderiza uma cena de teste em cada formato pedido, fora do program
    // (nada do que está no ar muda; a imagem pode travar se o computador não der conta), e mede
    // o custo de um quadro e o processador. Durante: performanceTestProgress; um
    // performanceTestMeasured por formato, na ordem; no fim performanceTestFinished(true). Cancelar,
    // trocar o formato do projeto ou uma falha (motivo em errorOccurred) terminam com
    // performanceTestFinished(false), sem mais amostras. Um teste de cada vez: pedido com outro
    // rodando é ignorado. Quem decide quando pode testar (nada no ar) é o controlador.
    virtual void startPerformanceTest(const PerformanceTestRequest &request)
    {
        Q_UNUSED(request)
        emit errorOccurred(tr("Este motor não faz teste de desempenho."));
        emit performanceTestFinished(false);
    }
    virtual void cancelPerformanceTest() {}

    // Saídas de áudio do computador (para ouvir na técnica). Vazio se o motor não tem.
    virtual QList<DeviceInfo> audioOutputDevices() const { return {}; }
    // Configurações › Áudio: saída de monitoramento, atraso e mono dos canais do mixer.
    // loadProject já aplica as do projeto; este comando é para quando só elas mudaram.
    virtual void setAudioSettings(const AudioSettings &settings) { Q_UNUSED(settings) }
    // Recria o que toca nestes dispositivos (o monitoramento, se for um deles, e as saídas de
    // setAudioOutputs): voltou (interface reconectada), caiu, ou o operador o escolheu de novo.
    // O que toca em outros dispositivos continua sem corte.
    virtual void reapplyAudioDevices(const QStringList &devices) { Q_UNUSED(devices) }
    // Roteamento de um canal do mixer (AudioMixes: bit 0 = Master, bits 1–5 = buses A–E).
    // loadProject usa o `mixes` de cada canal; quem decide o que vale (só buses ativos) é o
    // AudioRouting. O som dos inputs (vídeo, câmera) vai sempre só para o Master.
    virtual void setAudioMixes(AudioChannelId channel, AudioMixes::Mask mixes)
    {
        Q_UNUSED(channel)
        Q_UNUSED(mixes)
    }
    // Toca cada mixagem pedida num dispositivo de saída (buses com saída física, fones), fora
    // do monitoramento da libobs. Troca a lista toda; rota que já tocava continua sem corte.
    // Dispositivo que não existe fica calado até reapplyAudioDevices.
    virtual void setAudioOutputs(const QList<AudioOutputRoute> &routes) { Q_UNUSED(routes) }
    // Solo nos fones: a rota `route` (a dos fones, já mandada por setAudioOutputs) toca só o som
    // do input, depois dos filtros da aba Áudio e do ganho, e antes do mudo, do "Áudio segue
    // vídeo" e do atraso (pré-fader, como o PFL de uma mesa). A identidade da rota não muda
    // (silentAudioOutputs continua igual); NoInput devolve a rota à mixagem dela. O motor segue o
    // input quando as fontes dele são refeitas. Input sem fonte com som: a rota fica em silêncio.
    // Um solo por vez: um pedido novo substitui o anterior.
    virtual void setAudioSolo(const AudioOutputRoute &route, InputId input)
    {
        Q_UNUSED(route)
        Q_UNUSED(input)
    }
    // Rotas de setAudioOutputs que deviam tocar e estão caladas: o dispositivo recusou abrir ou
    // a placa parou com erro (USB que soltou e voltou, troca de taxa no sistema, repouso).
    virtual QList<AudioOutputRoute> silentAudioOutputs() const { return {}; }
    // Taxa de amostragem do áudio do motor, em Hz. Só muda ao reabrir o 4clip.
    virtual int audioSampleRate() const { return DefaultAudioSampleRate; }

    // Superfícies de vídeo nativas. Motores que não desenham vídeo (simulado, testes)
    // ficam com estes padrões e a interface mostra placeholders.
    virtual bool supportsDisplays() const { return false; }
    virtual DisplayId createDisplay(WId nativeView, QSize pixelSize, DisplayTarget target)
    {
        Q_UNUSED(nativeView)
        Q_UNUSED(pixelSize)
        Q_UNUSED(target)
        return NoDisplay;
    }
    virtual void resizeDisplay(DisplayId display, QSize pixelSize)
    {
        Q_UNUSED(display)
        Q_UNUSED(pixelSize)
    }
    virtual void destroyDisplay(DisplayId display) { Q_UNUSED(display) }
    // Pausa ou retoma o desenho de um display (janela escondida não precisa de quadros).
    virtual void setDisplayEnabled(DisplayId display, bool enabled)
    {
        Q_UNUSED(display)
        Q_UNUSED(enabled)
    }

    // Miniaturas: quadros pequenos, atualizados algumas vezes por segundo e desenhados pelo
    // próprio QML (grade de inputs, multiview, monitores sem janela nativa). O motor só
    // produz as chaves pedidas e entrega cada quadro por thumbnailReady.
    virtual bool supportsThumbnails() const { return false; }
    virtual void setThumbnailKeys(const QList<int> &keys) { Q_UNUSED(keys) }

    // Medidores por input: só os inputs pedidos são medidos (o resto não gasta nada) e chegam
    // em lotes por inputAudioLevels. Lista vazia desliga. Ids desconhecidos são ignorados.
    virtual void setMeteredInputs(const QList<InputId> &inputs) { Q_UNUSED(inputs) }

    // Conta-gotas do chroma key: um quadro do conteúdo do input SEM os filtros da aba Imagem
    // (cor e chroma), para o operador escolher a cor da chave na imagem crua (com o chroma
    // ligado, o verde já sumiu da miniatura). Só quando supportsInputFrames: cada pedido tem
    // exatamente uma resposta por inputFrameReady, depois de voltar ao laço de eventos;
    // imagem vazia quando não deu (input que não existe, sem vídeo).
    virtual bool supportsInputFrames() const { return false; }
    virtual void requestInputFrame(InputId input) { Q_UNUSED(input) }

    // Prévia do diálogo "Adicionar input": uma fonte TEMPORÁRIA feita de `draft` com a mesma
    // fábrica de addInput (o que aparece é o que será adicionado), mas fora do projeto: não
    // entra em program, preview, overlays, multiview, gravação, saídas nem no mixer, e não toca
    // som. Só existe uma: um novo setDraftPreview troca a anterior; clearDraftPreview solta tudo
    // (a câmera do rascunho desliga). Aparece em DisplayTarget::Kind::Draft e na miniatura
    // DraftThumbnailKey. O id do rascunho é ignorado. Quem decide quando chamar (debounce,
    // validação, limpeza) é o DraftPreviewController.
    virtual void setDraftPreview(const Input &draft) { Q_UNUSED(draft) }
    virtual void clearDraftPreview() {}
    // true quando o motor produz a miniatura DraftThumbnailKey (mesmo sem as outras miniaturas).
    virtual bool supportsDraftPreview() const { return supportsThumbnails(); }

    // Saídas externas do motor (NDI, SDI, câmera virtual). `slot` é a saída externa (0 a
    // ExternalOutputCount-1); um novo start no mesmo slot troca o que ele mostra. O estado real
    // chega por engineOutputStateChanged; destino sem suporte falha (estado false).
    virtual bool supportsEngineOutput(EngineOutputKind kind) const
    {
        Q_UNUSED(kind)
        return false;
    }
    virtual void startEngineOutput(int slot, const EngineOutputRequest &request)
    {
        Q_UNUSED(request)
        emit engineOutputStateChanged(slot, false);
    }
    virtual void stopEngineOutput(int slot) { Q_UNUSED(slot) }
    // O runtime do NDI de que a saída (e depois o input) NDI dependem. Só informa: quem decide o
    // que oferecer ao operador é o controlador. Missing e Incomplete explicam por que
    // supportsEngineOutput(Ndi) é false; NotInThisEngine quando o motor nem procura o NDI.
    virtual RuntimeState ndiRuntime() const { return RuntimeState::NotInThisEngine; }
    // Procura fontes NDI na rede enquanto ligado (o Adicionar input aberto na aba NDI). A lista
    // chega por ndiSourcesChanged sempre que muda, e uma vez logo depois de ligar (na fila do
    // Qt). Desligar para de procurar. Sem runtime do NDI pronto: nada.
    virtual void setNdiDiscovery(bool on) { Q_UNUSED(on) }

signals:
    void transitionProgress(double position);
    void transitionFinished();
    // A transição pedida não pôde rodar como configurada e virou Fade (ver startTransition).
    // `reason` é texto para o operador, já traduzido.
    void transitionFallback(const QString &reason);
    void recordingStateChanged(bool active);
    // Um arquivo da gravação do program ficou completo: a parte que a gravação dividida fechou
    // (por tempo ou tamanho) e, ao parar, o último. Parar com erro também avisa o último, se ele
    // ficou no disco com conteúdo. Já pode ser copiado (nuvem).
    void recordingFileClosed(const QString &path);
    void streamingStateChanged(bool active);
    // fps, tempo de render e CPU medidos; GPU < 0 quando o motor não sabe medir.
    void statsUpdated(double fps, double renderMs, double cpuPercent, double gpuPercent);
    void audioLevels(int channel, double leftDb, double rightDb); // channel: AudioChannelId
    // Pico de cada aparelho escutado em startDeviceProbe.
    void deviceProbeLevels(const QList<fourclip::AudioDeviceLevel> &levels);
    // Um lote com o nível de cada input pedido em setMeteredInputs, cerca de 20 vezes por
    // segundo enquanto houver pedido (thread do Qt).
    void inputAudioLevels(const QList<fourclip::InputAudioLevel> &levels);
    void thumbnailReady(int key, const QImage &image);
    // Resposta de requestInputFrame (vazia se não deu).
    void inputFrameReady(int input, const QImage &image);
    // index começa em 0; count = itens da sequência.
    void sequencePositionChanged(int input, int index, int count);
    // Posição e duração da mídia de um input, algumas vezes por segundo enquanto toca.
    // state: valor de MediaState. Duração 0 = desconhecida (ao vivo, imagem). `input` é
    // DraftThumbnailKey para a mídia da prévia do "Adicionar input"; ao soltar a prévia (ou a
    // mídia de um input sumir), um último aviso com MediaState::None.
    void mediaStatusChanged(int input, int positionMs, int durationMs, int state);
    // Sinal de um input que recebe pela rede (Stream, NDI), valor de InputSignal: Connecting ao criar
    // ou refazer a fonte, Live quando quadros (vídeo ou som) chegam, Lost quando param por alguns
    // segundos (a fonte continua tentando, se o input pede), PortInUse quando a porta em que ele
    // escuta está com outro programa (sempre depois de Connecting: só quando continua ocupada na
    // conferência seguinte, ListenerPortProbe::RetryMs depois; a fonte espera e tenta de novo a
    // cada RetryMs e, livre, volta a Connecting), AddressMissing do mesmo jeito quando o endereço
    // de "Escutar em" não é deste computador. Só avisa quando muda. `input` é
    // DraftThumbnailKey para a prévia do "Adicionar input". Input removido: sem aviso.
    void inputSignalChanged(int input, int signal);
    // Fontes NDI na rede agora, enquanto setNdiDiscovery(true) (thread do Qt).
    void ndiSourcesChanged(const QList<fourclip::NdiSourceInfo> &sources);
    // As câmeras do sistema na leitura pedida por scanCameras (thread do Qt). `id` é o que vai em
    // Input::settings["device"]; `name` é o do aparelho (dois iguais podem ter o mesmo nome).
    void camerasScanned(const QList<fourclip::DeviceInfo> &cameras);
    // Saúde das saídas (taxa, quadros perdidos), uma vez por segundo.
    void outputStatsUpdated(const fourclip::OutputStats &stats);
    // Loudness do program (EBU R128), em LUFS: momentânea (400 ms) e curta (3 s).
    // Valor muito baixo (< -70) = silêncio.
    void programLoudness(double momentaryLufs, double shortTermLufs);
    // Saída externa do motor no ar (true) ou parada/recusada (false).
    void engineOutputStateChanged(int slot, bool active);
    // Formato de vídeo em vigor depois de setVideoFormat (ou de um loadProject recusado).
    void videoFormatChanged(const fourclip::VideoFormat &format);
    // Processamento em vigor depois de setVideoProcessing (ou de um loadProject recusado).
    void videoProcessingChanged(const fourclip::VideoProcessing &processing);
    // MultiCorder gravando (algum arquivo ISO aberto) ou parado.
    void isoRecordingStateChanged(bool active);
    // O ISO de `input` não começou ou parou no meio (disco cheio, encoder recusou).
    void isoRecordingFailed(int input, const QString &reason);
    // Replay guardando os últimos segundos (true) ou desligado (false).
    void replayBufferStateChanged(bool active);
    void replaySaved(const QString &path);
    void replayFailed(const QString &reason);
    // Teste de desempenho: formato `formatIndex` do pedido em andamento, quanto do teste inteiro
    // já foi (0 a 1) e os segundos que faltam.
    void performanceTestProgress(int formatIndex, double fraction, int secondsLeft);
    void performanceTestMeasured(const fourclip::FormatMeasurement &sample);
    void performanceTestFinished(bool completed);
    // Falha que o operador precisa ver (ex.: câmera desconectada, transmissão caiu).
    void errorOccurred(const QString &message);
};

} // namespace fourclip
