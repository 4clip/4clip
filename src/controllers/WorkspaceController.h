#pragma once

#include "WorkspaceLayout.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Divisões da janela principal (monitores × grade, monitores × mixer): o operador arrasta, o
// valor fica no preset; dois cliques na divisão voltam ao automático. O QML só desenha.
class WorkspaceController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // < 0 = automático.
    Q_PROPERTY(double topFraction READ topFraction NOTIFY changed)
    Q_PROPERTY(double mixerFraction READ mixerFraction NOTIFY changed)
    // Faixa da Playlist: "hidden", "open" ou "compact".
    Q_PROPERTY(QString playlistDock READ playlistDock WRITE setPlaylistDock NOTIFY changed)

public:
    explicit WorkspaceController(QObject *parent = nullptr);

    void reset(const WorkspaceLayout &layout);
    const WorkspaceLayout &layout() const { return m_layout; }

    double topFraction() const { return m_layout.topFraction; }
    double mixerFraction() const { return m_layout.mixerFraction; }
    QString playlistDock() const { return WorkspaceLayout::dockName(m_layout.playlistDock); }
    void setPlaylistDock(const QString &dock);
    // Botão Playlist do rodapé: mostra a faixa (aberta) ou esconde.
    Q_INVOKABLE void togglePlaylistDock();

    // Proporções vindas do arraste; ficam dentro dos limites.
    Q_INVOKABLE void setTopFraction(double fraction);
    Q_INVOKABLE void setMixerFraction(double fraction);
    Q_INVOKABLE void resetTop() { setTopFraction(WorkspaceLayout::Auto); }
    Q_INVOKABLE void resetMixer() { setMixerFraction(WorkspaceLayout::Auto); }

    // A divisão foi solta. Só grava se ela andou (um clique sem arrastar não troca o automático
    // por um tamanho fixo); dois cliques parados dentro de `doubleClickMs` voltam ao automático.
    // Tamanhos em px; `nowMs` é o relógio de quem chama (testes passam o seu).
    Q_INVOKABLE void topReleased(double sizeAtPress, double size, double total, double nowMs, int doubleClickMs);
    Q_INVOKABLE void mixerReleased(double sizeAtPress, double size, double total, double nowMs, int doubleClickMs);

    // Altura da faixa de cima: a escolhida pelo operador ou a automática (ver WorkspaceLayout).
    Q_INVOKABLE double topHeight(double totalHeight, double wantedHeight) const;
    // Largura do mixer: a escolhida ou `autoWidth`.
    Q_INVOKABLE double mixerWidth(double totalWidth, double autoWidth) const;

signals:
    void changed();

private:
    // O que um "soltar" significou para uma divisão.
    enum class Release { Moved, Click, DoubleClick };
    static constexpr double MovedThresholdPx = 1.0;

    Release classify(double sizeAtPress, double size, double nowMs, int doubleClickMs, double &lastClickMs) const;
    void apply(const WorkspaceLayout &layout);

    WorkspaceLayout m_layout;
    double m_lastTopClickMs = -1.0;
    double m_lastMixerClickMs = -1.0;
};

} // namespace fourclip
