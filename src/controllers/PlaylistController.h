#pragma once

#include "Playlist.h"

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;
class PlaylistModel;
class SwitcherController;

// Playlist do rodapé (App.playlist), como a Playlist do vMix: os inputs da lista vão ao ar
// sozinhos, um depois do outro, cada um pelo seu tempo, com a transição escolhida. Regras:
//  - Iniciar põe o primeiro item no ar; o tempo de cada item conta desde o começo da
//    transição dele (como no vMix);
//  - no fim do tempo vai o próximo; no último, volta ao primeiro (repetir) ou para;
//  - item cujo input já está no program não roda transição: só conta o tempo;
//  - transição do operador em andamento na hora da troca: a Playlist espera ela acabar;
//  - input apagado sai da lista; a lista vazia para;
//  - abrir outro preset para a Playlist e carrega a dele.
// A grade e os botões continuam livres enquanto ela toca: um corte do operador não a para.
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
    // Posição do item no ar pela Playlist (0…); -1 parada ou quando o item no ar saiu da lista.
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY positionChanged)
    // Quanto falta para o próximo item, "0:07"; vazio parada.
    Q_PROPERTY(QString remainingText READ remainingText NOTIFY clockChanged)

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
    int currentIndex() const { return m_current; }
    QString remainingText() const;
    // Milissegundos até o próximo item (0 enquanto espera uma transição do operador); -1 parada.
    int remainingMs() const;

    Q_INVOKABLE void addInput(int inputId);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void move(int row, int toRow);
    // "10" (segundos) ou "1:30". false se o texto não é um tempo (o anterior fica).
    Q_INVOKABLE bool setDuration(int row, const QString &text);
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    // Pula para o próximo item agora, sem esperar o tempo.
    Q_INVOKABLE void next();

signals:
    void changed();
    void runningChanged();
    void positionChanged();
    void clockChanged();

private:
    void goTo(int index);
    void air(int index);
    void runTransition(InputId input);
    void onTransitioningChanged();
    void dropMissingInputs();
    void setCurrent(int index);
    void followRemoval(int row);
    void followCurrentRemoval(int row);

    const InputModel *m_inputs = nullptr;
    QPointer<SwitcherController> m_switcher;
    PlaylistModel *m_model = nullptr;
    Playlist m_playlist;
    bool m_running = false;
    int m_current = -1; // no ar pela Playlist; -1 também quando o item no ar saiu da lista
    int m_resumeAfter = -1; // com o item no ar fora da lista: o próximo vem depois desta posição
    int m_pending = -1; // a vez deste item chegou durante uma transição do operador
    QTimer m_itemTimer;
    QTimer m_clock;
};

} // namespace fourclip
