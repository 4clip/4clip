#pragma once

#include "Engine.h"
#include "MediaRelocation.h"

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

class InputModel;
class OnAirSourceUpdates;
class OverlayController;
class PresetsController;
class SwitcherController;

// "Localizar…" de arquivos movidos ou apagados, num preset da tela de presets ou no projeto
// aberto. Valida o arquivo escolhido, troca o caminho em todos os inputs que o usam e procura
// os outros faltando a partir do lugar novo (MediaRelocation).
//
// Num preset fechado a troca é gravada no .4clip na hora (gravação segura, mesmo formato):
// a tela diz isso, e o preset já abre certo em qualquer computador. Se o preset for o aberto
// agora, os inputs abertos também mudam, senão o salvamento automático desfaria a troca.
// No projeto aberto, a fonte de cada input trocado é recriada no motor; o .4clip muda no
// próximo salvamento. Um input no ar não é recriado na hora (OnAirSourceUpdates): a Lista
// que toca não volta ao começo; a fonte nova entra quando ele sai do ar.
//
// Resultado de locate*: {status, file, others}. status: "found", "otherName" (achado, com
// outro nome: vale, e a tela avisa), "otherType" (outro tipo de mídia: recusado), "missing"
// (o escolhido não existe), "notUsed" (nenhum input usa mais o arquivo que faltava: a tela
// estava velha) ou "failed" (não gravou o .4clip; o motivo vai em `failed`).
// others: quantos outros arquivos faltando foram achados junto. waiting: quantos inputs
// trocados estão no ar e mudam quando saírem dele.
class MissingMediaController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    struct Parts
    {
        Engine *engine = nullptr;
        InputModel *inputs = nullptr;
        PresetsController *presets = nullptr;
        SwitcherController *switcher = nullptr;
        OverlayController *overlays = nullptr;
        std::function<QString()> mediaFolder; // pasta de mídia deste computador ("" = nenhuma)
    };

    explicit MissingMediaController(Parts parts, QObject *parent = nullptr);

    Q_INVOKABLE QVariantMap locateInPreset(const QString &presetPath, const QString &missingFile, const QUrl &chosen);
    Q_INVOKABLE QVariantMap locateInProject(const QString &missingFile, const QUrl &chosen);
    // [{file, fileName, folder}] dos arquivos do input aberto que não existem.
    Q_INVOKABLE QVariantList missingOf(int inputId) const;
    // Onde o seletor de arquivo começa: a pasta de mídia, se existe; senão a pasta do .4clip.
    Q_INVOKABLE QUrl startFolder(const QString &presetPath) const;

signals:
    void failed(const QString &message);

private:
    static QVariantMap refusal(MediaRelocation::Match match);
    QVariantMap failure(const QString &error);
    static QVariantMap notUsed();
    static QVariantMap success(MediaRelocation::Match match, const QList<Relocation> &relocations, int waiting);
    // Devolve quantos inputs trocados ficaram esperando sair do ar.
    int applyToOpenProject(const QList<Relocation> &relocations);

    InputModel *m_inputs = nullptr;
    OnAirSourceUpdates *m_sources = nullptr;
    PresetsController *m_presets = nullptr;
    std::function<QString()> m_mediaFolder;
};

} // namespace fourclip
