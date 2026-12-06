#pragma once

#include "HymnEvents.h"
#include "HymnFrame.h"
#include "HymnSource.h"
#include "InputBinding.h"
#include "KnownHymns.h"
#include "PluginTypes.h"
#include "OutputAliases.h"

#include <QHash>
#include <QObject>
#include <QVariantList>

#include <optional>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::meuhinario {

// As apresentações do preset e os inputs Hinário que as mostram. Cada mudança (ação, hino
// novo, configuração trocada) redesenha os quadros de todos os inputs da apresentação e guarda
// o estado em cada um deles (preset). Telão e câmera na mesma apresentação andam juntos, cada
// um com as linhas por tela da sua configuração. Troca de hino ou de estrofe vira o evento
// hymn.changed (HymnEvents).
class PresentationHub : public QObject
{
    Q_OBJECT
    // Muda a cada alteração: o QML relê inputView/queue quando ela muda.
    Q_PROPERTY(int revision READ revision NOTIFY changed)
    // Fila e hino da apresentação principal (janela Hinário).
    Q_PROPERTY(QVariantList queue READ queue NOTIFY changed)
    Q_PROPERTY(QVariantMap current READ current NOTIFY changed)
    // O input das setas da janela Hinário (o primeiro da apresentação principal); -1 sem nenhum.
    Q_PROPERTY(int mainInputId READ mainInput NOTIFY changed)
    Q_PROPERTY(bool windowOpen READ windowOpen WRITE setWindowOpen NOTIFY windowOpenChanged)

public:
    PresentationHub(plugin::PluginHost *host, HymnSource *source, LibraryStore *store, const QString &framesDir,
                    QObject *parent = nullptr);

    int revision() const { return m_revision; }
    QVariantList queue() const;
    QVariantMap current() const;
    bool windowOpen() const { return m_windowOpen; }
    void setWindowOpen(bool open);

    // Os inputs do plugin mudaram (PluginHost): refaz os vínculos a partir do preset.
    void syncInputs();
    // Configurações ou hinos do cache mudaram: redesenha tudo.
    void redrawAll();
    bool runAction(const QString &actionId, InputId input);
    // O input Hinário de uma ação: o pedido (se é do plugin); sem input, o do plugin que está
    // no ar, senão o primeiro da grade. NoInput se não há nenhum.
    InputId targetOf(InputId input) const;
    // O primeiro input (na grade) da apresentação principal: a da janela Hinário e do state
    // da API. NoInput sem input Hinário.
    InputId mainInput() const { return firstInputOf(mainPresentation()); }
    // A apresentação `id` como está agora (vazia se ainda não existe). Só consulta.
    Presentation presentation(const QString &id) const { return m_presentations.value(id); }
    // A configuração escolhida; se ela sumiu da conta (ou não há conta), a padrão; sem nenhuma,
    // o desenho padrão do panel.html.
    PresentationSetting settingFor(int settingId) const;
    // O que um input com esta ligação desenha de `show` (configuração e fundo transparente): o
    // mesmo quadro no ar (redraw) e na prévia do "Adicionar input" (HymnDraftPreview).
    HymnFrame frameFor(const Presentation &show, const InputBinding &binding) const;
    // A apresentação de um input Hinário (vazio se não é do plugin).
    QString presentationOf(InputId input) const
    {
        const auto found = m_bindings.constFind(input);
        return found == m_bindings.cend() ? QString() : found->presentation;
    }
    // Como presentHymn/enqueue, numa apresentação qualquer (API do 4clip com `input`).
    void presentHymnIn(const QString &presentation, int hymnId);
    void enqueueIn(const QString &presentation, int hymnId);
    // false: apresentação vazia, posição fora da fila ou (remover) o hino atual. Mover para a
    // mesma posição, dentro da fila, dá certo sem mudar nada.
    bool removeFromQueueIn(const QString &presentation, int index);
    bool moveInQueueIn(const QString &presentation, int from, int to);

    // Para a aba do input e a janela: {settingId, presentation, hymn: {id, number, name}, visible,
    // transparentBackground, index, count, canPrevious, canNext (as setas ‹ › fariam algo: Presentation::canStep),
    // slides: [{label, preview, verse, offset, chorus, current}]}
    Q_INVOKABLE QVariantMap inputView(int inputId) const;
    Q_INVOKABLE void setInputSetting(int inputId, int settingId);
    // Fundo transparente do input (InputBinding::transparentBackground); só este input muda.
    Q_INVOKABLE void setInputTransparent(int inputId, bool transparent);
    Q_INVOKABLE void jump(int inputId, int verse, int offset);
    // Janela Hinário (apresentação principal).
    Q_INVOKABLE void presentHymn(int hymnId);
    Q_INVOKABLE void enqueue(int hymnId);
    Q_INVOKABLE void moveInQueue(int from, int to);
    Q_INVOKABLE void removeFromQueue(int index);

signals:
    void changed();
    void windowOpenChanged();

private:
    QString mainPresentation() const;
    InputId firstInputOf(const QString &presentation) const;
    int linesFor(InputId input) const;
    bool step(InputId input, int delta);
    bool changeHymn(InputId input, int delta);
    // Busca o hino e o põe na apresentação. `startVerse`: começa nessa estrofe com a letra
    // visível (Presentation::startHymnAt); nullopt: só atualiza os dados, mantendo a posição.
    void loadHymn(const QString &presentation, int hymnId, std::optional<int> startVerse);
    void adoptPresentations(const QList<plugin::InputRef> &refs);
    void applyFirstHymns(const QList<plugin::InputRef> &refs);
    void commit(const QString &presentation);
    // O "hymnal" do state da API (HymnalState), da apresentação principal; sem ela, tira.
    void publishState();
    void redraw(InputId input);
    void publishPosition(InputId input);
    QString statusOf(InputId input) const;
    QVariantList slidesView(InputId input) const;

    plugin::PluginHost *m_host = nullptr;
    HymnSource *m_source = nullptr;
    LibraryStore *m_store = nullptr;
    KnownHymns m_known; // dados da fila do state, sem reler o disco a cada tela
    SlideOutput m_output; // panel.html (fonte web local) ou quadro PNG
    HymnEvents m_events;
    QList<InputId> m_order; // inputs do plugin na ordem da grade
    QHash<InputId, InputBinding> m_bindings;
    QHash<QString, Presentation> m_presentations;
    int m_revision = 0;
    bool m_windowOpen = false;
};

} // namespace fourclip::meuhinario
