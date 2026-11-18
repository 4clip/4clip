#pragma once

#include "Input.h"
#include "Project.h"

#include <QImage>
#include <QList>
#include <QObject>
#include <QSize>
#include <QString>
#include <QWindow>

namespace take {

enum class TransitionKind {
    Cut,
    Fade,
    Merge,
    Wipe,
    Stinger,
};

// O que uma superfície de vídeo mostra.
struct DisplayTarget
{
    enum class Kind {
        Preview, // o input em preview
        Program, // a saída final: program + overlays + FTB
        Input,   // um input específico (miniaturas, multiview)
    };

    Kind kind = Kind::Program;
    InputId input = NoInput;
};

// Dispositivo que um input pode usar (câmera, tela). `id` vai nas configurações do input.
struct DeviceInfo
{
    QString id;
    QString name;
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
    int splitSeconds = 0;   // 0 = não divide por tempo
    int splitMegabytes = 0; // 0 = não divide por tamanho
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

using DisplayId = int;
inline constexpr DisplayId NoDisplay = 0;

// Chave de uma miniatura: o id do input, ou uma das chaves especiais abaixo.
inline constexpr int ProgramThumbnailKey = -100;
inline constexpr int PreviewThumbnailKey = -101;

inline int thumbnailKey(const DisplayTarget &target)
{
    switch (target.kind) {
    case DisplayTarget::Kind::Program: return ProgramThumbnailKey;
    case DisplayTarget::Kind::Preview: return PreviewThumbnailKey;
    case DisplayTarget::Kind::Input: return target.input;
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
    virtual void setInputAudio(InputId input, const InputAudio &audio)
    {
        Q_UNUSED(input)
        Q_UNUSED(audio)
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

    // Mídia do input (vídeo, lista): tocar/pausar, recomeçar, parar e ir para um ponto. O estado
    // real chega por mediaStatusChanged (também quando a mídia avança sozinha).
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

    // Dispositivos disponíveis para um tipo de input (câmeras, telas). Vazio se não se aplica.
    virtual QList<DeviceInfo> devices(InputKind::Value kind) const
    {
        Q_UNUSED(kind)
        return {};
    }

    virtual void setPreviewSource(InputId input) = 0;
    virtual void setProgramSource(InputId input) = 0;

    // Transição automática do preview para o program. Ao terminar, emite transitionFinished().
    virtual void startTransition(TransitionKind kind, int durationMs) = 0;
    // Posição manual da T-bar (0 a 1). Quem encerra a transição manual é o SwitcherController.
    virtual void setTransitionPosition(TransitionKind kind, double position) = 0;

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

    virtual void setAudioVolume(int channel, double db) = 0;
    virtual void setAudioMuted(int channel, bool muted) = 0;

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

signals:
    void transitionProgress(double position);
    void transitionFinished();
    void recordingStateChanged(bool active);
    void streamingStateChanged(bool active);
    // fps, tempo de render e CPU medidos; GPU < 0 quando o motor não sabe medir.
    void statsUpdated(double fps, double renderMs, double cpuPercent, double gpuPercent);
    void audioLevels(int channel, double leftDb, double rightDb);
    void thumbnailReady(int key, const QImage &image);
    // index começa em 0; count = itens da sequência.
    void sequencePositionChanged(int input, int index, int count);
    // Posição e duração da mídia de um input, algumas vezes por segundo enquanto toca.
    // state: valor de MediaState. Duração 0 = desconhecida (ao vivo, imagem).
    void mediaStatusChanged(int input, int positionMs, int durationMs, int state);
    // Saúde das saídas (taxa, quadros perdidos), uma vez por segundo.
    void outputStatsUpdated(const take::OutputStats &stats);
    // Loudness do program (EBU R128), em LUFS: momentânea (400 ms) e curta (3 s).
    // Valor muito baixo (< -70) = silêncio.
    void programLoudness(double momentaryLufs, double shortTermLufs);
    // Falha que o operador precisa ver (ex.: câmera desconectada, transmissão caiu).
    void errorOccurred(const QString &message);
};

} // namespace take
