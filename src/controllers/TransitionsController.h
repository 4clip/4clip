#pragma once

#include "TransitionButtons.h"
#include "TransitionFallback.h"

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace airo {

// Os 4 botões de transição do painel (Configurações › Transições): tipo, duração, direção do
// Wipe e o vídeo, ponto de corte e trilha do Stinger. Gravados no preset.
// O SwitcherController lê daqui o que cada botão roda; antes de mandar ao motor, passa por
// forAir(), que troca o Stinger sem vídeo por Fade (e avisa se o arquivo sumiu).
class TransitionsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Um mapa por botão: index, name ("Fade", "Stinger 1"...), kind, durationMs, wipeDirection
    // ("left"...), videoPath, videoName, cutPointUnit ("ms" | "percent"), cutPoint, audioPath,
    // audioName, needsVideo (Stinger sem vídeo: roda como Fade), videoMissing (o vídeo escolhido
    // não existe) e audioMissing (a trilha escolhida não existe).
    Q_PROPERTY(QVariantList buttons READ buttonsForQml NOTIFY buttonsChanged)
    // Tipos ("Cut", "Fade"...: nomes do vMix, não traduzidos) e direções ("left"...) aceitos.
    Q_PROPERTY(QStringList kinds READ kinds CONSTANT)
    Q_PROPERTY(QStringList wipeDirections READ wipeDirections CONSTANT)
    Q_PROPERTY(int minDurationMs READ minDurationMs CONSTANT)
    Q_PROPERTY(int maxDurationMs READ maxDurationMs CONSTANT)

public:
    explicit TransitionsController(QObject *parent = nullptr);
    // `exists` decide se um arquivo existe (os testes trocam o disco por uma lista).
    TransitionsController(PlayableTransition::FileExists exists, QObject *parent);

    // Os botões de um preset aberto. Não é edição: não emite changed().
    void reset(const TransitionButtons &buttons);
    const TransitionButtons &buttons() const { return m_buttons; }
    // Botão fora de 0..3: o primeiro.
    TransitionSpec button(int index) const;
    QString nameAt(int index) const;
    QStringList names() const { return TransitionButtonList::names(m_buttons); }
    std::optional<int> indexNamed(const QString &name) const;
    // Troca um botão inteiro (API, SetTransitionEffect/Duration). Valores fora dos limites são
    // ajustados; índice inválido é ignorado.
    void setButton(int index, const TransitionSpec &spec);
    // Troca dois botões de lugar num passo só (obs-websocket SetCurrentSceneTransition põe o
    // pedido no botão 1). Índice inválido ou igual: nada muda.
    void swapButtons(int first, int second);

    // O que o motor deve rodar para `configured` (ver PlayableTransition). Vídeo que sumiu do
    // disco: emite warning() e devolve Fade com a mesma duração.
    TransitionSpec forAir(const TransitionSpec &configured);

    // Edição pela tela. Índice ou valor desconhecido: ignorado. setField usa os campos de
    // TransitionEdit (kind, durationMs, wipeDirection, video, audio, cutPoint, cutPointUnit).
    Q_INVOKABLE void setField(int index, const QString &field, const QVariant &value);
    Q_INVOKABLE void setKind(int index, const QString &kind);
    Q_INVOKABLE void setDuration(int index, int durationMs);
    Q_INVOKABLE void setWipeDirection(int index, const QString &direction);
    // Caminho local ou URL file:// (do seletor de arquivo). Vazio tira o arquivo.
    Q_INVOKABLE void setStingerVideo(int index, const QString &path);
    Q_INVOKABLE void setStingerAudio(int index, const QString &path);
    Q_INVOKABLE void setCutPoint(int index, int value);
    Q_INVOKABLE void setCutPointUnit(int index, const QString &unit);

    // Transição própria de um input (o mapa "transition" do rascunho; vazio = a padrão).
    // describeOwn: o mesmo formato de um item de `buttons` (sem index), com isDefault e, na
    // padrão, os valores do botão 1. editOwn: o mapa novo depois de trocar um campo; kind ""
    // volta à padrão e escolher um tipo parte do primeiro botão desse tipo.
    Q_INVOKABLE QVariantMap describeOwn(const QVariantMap &transition) const;
    Q_INVOKABLE QVariantMap editOwn(const QVariantMap &transition, const QString &field,
                                    const QVariant &value) const;

    QVariantList buttonsForQml() const;
    static QStringList kinds() { return Transitions::kindNames(); }
    static QStringList wipeDirections() { return Transitions::directionNames(); }
    static int minDurationMs() { return TransitionSpec::MinDurationMs; }
    static int maxDurationMs() { return TransitionSpec::MaxDurationMs; }

signals:
    void buttonsChanged();
    // O operador mudou um botão: o preset aberto mudou.
    void changed();
    // Aviso para o operador (texto traduzido), ex.: o vídeo do stinger não foi encontrado.
    void warning(const QString &message);

private:
    static bool isValidIndex(int index) { return index >= 0 && index < TransitionButtonCount; }
    template<typename Edit>
    void edit(int index, Edit change);
    QVariantMap buttonForQml(int index, const QString &name) const;
    QVariantMap specForQml(const TransitionSpec &spec) const;
    TransitionSpec startingPointFor(TransitionKind kind) const;

    TransitionButtons m_buttons = TransitionButtonList::defaults();
    PlayableTransition::FileExists m_exists;
};

} // namespace airo
