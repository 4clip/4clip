#pragma once

#include "Playlist.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace fourclip {

class InputModel;
class PlaylistClock;
class PlaylistModel;
class SwitcherController;

// Playlist do rodapé (App.playlist), como a Playlist do vMix: os inputs da lista vão ao ar
// sozinhos, um depois do outro, cada um pelo seu tempo, com a transição escolhida. Regras:
//  - Iniciar põe o primeiro item no ar (ou o escolhido, em startAt); o tempo de cada item conta
//    desde o começo da transição dele (como no vMix);
//  - no fim do tempo vai o próximo; no último, volta ao primeiro (repetir) ou para;
//  - item em Auto fica o tempo do vídeo (sem a duração do arquivo, o tempo do item);
//  - item cujo input já está no program não roda transição: só conta o tempo;
//  - transição do operador em andamento na hora da troca: a Playlist espera ela acabar;
//  - o operador levou ao program um input que não é o da Playlist (corte, take, API...): ela
//    PAUSA, para nunca tirar do ar o que o operador escolheu; Retomar leva ao ar o próximo item.
//    Pausar à mão congela o tempo do item no ar, e Retomar continua de onde parou;
//  - input apagado sai da lista; a lista vazia para;
//  - abrir outro preset para a Playlist e carrega a dele.
// A grade e os botões continuam livres enquanto ela toca.
class PlaylistController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("PlaylistModel.h")
    Q_PROPERTY(fourclip::PlaylistModel *items READ items CONSTANT)
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(QString transition READ transition WRITE setTransition NOTIFY changed)
    Q_PROPERTY(bool loop READ loop WRITE setLoop NOTIFY changed)
    Q_PROPERTY(bool canAdd READ canAdd NOTIFY changed)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)
    // Pausou porque o operador levou outro input ao program (e não pelo botão Pausar).
    Q_PROPERTY(bool pausedByCut READ pausedByCut NOTIFY pausedChanged)
    // Nome do input que o operador levou ao ar quando a Playlist pausou sozinha.
    Q_PROPERTY(QString cutInputName READ cutInputName NOTIFY pausedChanged)
    // Posição do item no ar pela Playlist (0…); -1 parada ou quando o item no ar saiu da lista.
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY positionChanged)
    // Item que vai ao ar depois do atual; -1 parada ou no fim sem repetir.
    Q_PROPERTY(int nextIndex READ nextIndex NOTIFY nextChanged)
    // Nomes do input no ar pela Playlist e do próximo (vazio quando não há), para a faixa
    // compacta e o botão do rodapé.
    Q_PROPERTY(QString currentName READ currentName NOTIFY nextChanged)
    Q_PROPERTY(QString nextName READ nextName NOTIFY nextChanged)
    // Quanto falta para o próximo item, "0:07"; vazio parada.
    Q_PROPERTY(QString remainingText READ remainingText NOTIFY clockChanged)
    // Quanto do item no ar já passou (0..1), para a barra do cartão.
    Q_PROPERTY(double progress READ progress NOTIFY clockChanged)
    // Último item tirado, para o Desfazer.
    Q_PROPERTY(bool canRestore READ canRestore NOTIFY removedChanged)

public:
    static constexpr int ClockIntervalMs = 250;

    PlaylistController(const InputModel *inputs, SwitcherController *switcher, QObject *parent = nullptr);

    void reset(const Playlist &playlist);
    const Playlist &playlist() const { return m_playlist; }

    PlaylistModel *items() const { return m_model; }
    int count() const { return int(m_playlist.entries.size()); }
    QString transition() const { return m_playlist.transition; }
    void setTransition(const QString &name);
    bool loop() const { return m_playlist.loop; }
    void setLoop(bool loop);
    bool canAdd() const { return count() < Playlist::MaxEntries; }
    bool running() const { return m_running; }
    bool paused() const { return m_pause != Pause::None; }
    bool pausedByCut() const { return m_pause == Pause::OperatorCut; }
    QString cutInputName() const { return m_cutInputName; }
    int currentIndex() const { return m_current; }
    int nextIndex() const;
    QString currentName() const { return nameAt(m_current); }
    QString nextName() const { return nameAt(nextIndex()); }
    QString remainingText() const;
    double progress() const;
    bool canRestore() const { return m_removed.has_value(); }
    // Milissegundos até o próximo item (0 enquanto espera uma transição do operador); -1 parada.
    int remainingMs() const;

    Q_INVOKABLE void addInput(int inputId);
    // Ids na ordem dada, a partir da posição `row` (-1 ou além do fim: no fim). Ids que não
    // existem ficam de fora; para no limite de MaxEntries.
    Q_INVOKABLE void insertInputs(const QVariantList &inputIds, int row);
    Q_INVOKABLE void remove(int row);
    // Põe de volta o último item tirado, na posição em que estava.
    Q_INVOKABLE void restoreRemoved();
    Q_INVOKABLE void move(int row, int toRow);
    // "10" (segundos) ou "1:30". false se o texto não é um tempo (o anterior fica).
    Q_INVOKABLE bool setDuration(int row, const QString &text);
    Q_INVOKABLE void setDurationMs(int row, int durationMs);
    // Auto: o item fica o tempo do vídeo. Só para inputs de vídeo.
    Q_INVOKABLE void setAuto(int row, bool on);
    // O tempo deste item vale para todos (Auto só passa para os vídeos).
    Q_INVOKABLE void applyDurationToAll(int row);
    Q_INVOKABLE void start();
    // Começa (ou, tocando, pula) no item `row`.
    Q_INVOKABLE void startAt(int row);
    Q_INVOKABLE void stop();
    // Pula para o próximo item agora, sem esperar o tempo.
    Q_INVOKABLE void next();
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();

signals:
    void changed();
    void runningChanged();
    void pausedChanged();
    void positionChanged();
    // O próximo item muda com a posição, a lista, o repetir e o tocar.
    void nextChanged();
    void clockChanged();
    void removedChanged();

private:
    enum class Pause { None, Manual, OperatorCut };
    struct Removed
    {
        PlaylistEntry entry;
        int row = 0;
        bool wasOnAir = false; // era o item no ar: o desfazer volta a acendê-lo
    };

    bool isVideo(InputId input) const;
    QString nameAt(int row) const;
    void insertEntry(int row, const PlaylistEntry &entry);
    // Tira a linha sem guardar para o desfazer (input apagado).
    void removeRow(int row);
    void followInsertion(int row);
    void goTo(int index);
    void air(int index);
    void runTransition(InputId input);
    void onTransitioningChanged();
    void onProgramChanged();
    void setPause(Pause pause, const QString &cutName = {});
    void dropMissingInputs();
    void setCurrent(int index);
    void followRemoval(int row);
    void followCurrentRemoval(int row);

    const InputModel *m_inputs = nullptr;
    QPointer<SwitcherController> m_switcher;
    PlaylistModel *m_model = nullptr;
    PlaylistClock *m_itemClock = nullptr;
    Playlist m_playlist;
    bool m_running = false;
    Pause m_pause = Pause::None;
    QString m_cutInputName;
    InputId m_airedInput = NoInput; // o input que a Playlist levou ao ar por último
    std::optional<Removed> m_removed;
    int m_current = -1; // no ar pela Playlist; -1 também quando o item no ar saiu da lista
    int m_resumeAfter = -1; // com o item no ar fora da lista: o próximo vem depois desta posição
    int m_pending = -1; // a vez deste item chegou durante uma transição do operador
    int m_resumeTarget = -1; // pausada por corte com um item esperando: Retomar vai para ele
    QTimer m_clock;
};

} // namespace fourclip
