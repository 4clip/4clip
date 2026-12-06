#pragma once

#include "Engine.h"
#include "Input.h"
#include "NewInputAudio.h"

#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

class CameraCatalog;
class InputModel;
class InputSecrets;
class OverlayController;
class SwitcherController;

// Biblioteca de inputs do projeto: adicionar, editar, duplicar e remover.
// O QML manda rascunhos (ver InputDraft); aqui eles são validados, numerados e
// repassados ao modelo e ao motor. Remover um input tira ele do ar antes.
class InputsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("CameraCatalog.h")

    // Tipos para o trilho do diálogo: {kind, name, category, available, reason}
    Q_PROPERTY(QVariantList kinds READ kinds NOTIFY kindsChanged)
    // As câmeras do sistema guardadas (lista que muda sozinha quando a leitura chega).
    Q_PROPERTY(fourclip::CameraCatalog *cameras READ cameras CONSTANT)
    // Motivo da última recusa (validação), para o diálogo mostrar. Vazio se deu certo.
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    // Posições prontas (abas Posição e Camadas): {key, name, placement (mapa do Placement)}.
    Q_PROPERTY(QVariantList placementPresets READ placementPresets NOTIFY placementPresetsChanged)

public:
    InputsController(Engine *engine, InputModel *inputs, SwitcherController *switcher, OverlayController *overlays,
                     QObject *parent = nullptr);

    // Senhas das fontes (SRT) no cofre. Sem ele (testes), a senha só fica em memória.
    void setSecrets(const InputSecrets *secrets) { m_secrets = secrets; }
    // De onde vêm os padrões de áudio dos inputs novos (Configurações › Áudio, do preset aberto).
    // Obrigatória no App; sem ela (só nos testes) valem os da struct: câmera nasce com som.
    void setNewInputAudio(std::function<NewInputAudio()> source) { m_newInputAudio = std::move(source); }

    QVariantList kinds() const;
    QString lastError() const { return m_lastError; }
    QVariantList placementPresets() const;
    CameraCatalog *cameras() const { return m_cameras; }

    // Devolve o id do input criado, ou -1 se o rascunho não passou na validação. Com
    // `toPreview` verdadeiro no rascunho, o input novo vai ao preview (se o switcher aceitar).
    Q_INVOKABLE int add(const QVariantMap &draft);
    Q_INVOKABLE bool update(int inputId, const QVariantMap &draft);
    Q_INVOKABLE int duplicate(int inputId);
    Q_INVOKABLE void remove(int inputId);
    // Leva o input para a posição `position` (0 = primeiro) da grade completa (aba Todos).
    Q_INVOKABLE bool reorder(int inputId, int position);

    // Lista/Playlist e Slides: próximo e anterior item (página).
    Q_INVOKABLE void next(int inputId);
    Q_INVOKABLE void previous(int inputId);
    // Stream e NDI: refaz a conexão agora (sem "reconectar sozinho", é o jeito de voltar).
    Q_INVOKABLE void reconnect(int inputId);
    // ♪ do cartão: inverte o mudo do input no modelo e no motor (cala todas as fontes dele).
    Q_INVOKABLE void toggleMute(int inputId);
    // Botão direito no cartão: estreito (nome na vertical) ou normal. Só a grade muda; o motor não
    // sabe disso.
    Q_INVOKABLE void toggleMinimized(int inputId);

    // Rascunho preenchido com o input atual, para o painel de propriedades.
    Q_INVOKABLE QVariantMap draftFor(int inputId) const;
    // Rascunho vazio de um tipo, com nome padrão ("Câmera 4") e os padrões de áudio de novos
    // inputs (câmera muda, se pedido). A cópia (duplicate) não passa por aqui.
    Q_INVOKABLE QVariantMap newDraft(int kind) const;
    // Primeira porta, a partir da padrão (9000), em que nenhum outro input escuta. `inputId` é o
    // input sendo editado (-1 ao adicionar): a porta dele não conta como ocupada.
    Q_INVOKABLE int freeListenerPort(int inputId) const;
    // Validação sem gravar nada, para habilitar o botão "Adicionar". `inputId` é o input
    // sendo editado (-1 ao adicionar), para as regras que olham o projeto (camadas).
    Q_INVOKABLE QString check(const QVariantMap &draft, int inputId = -1) const;
    // "image", "video", "audio" ou "" (não suportado), pela extensão do arquivo.
    Q_INVOKABLE QString mediaType(const QString &file) const;
    // [{id, name}] das câmeras ou telas disponíveis para o tipo. Câmeras: as da última leitura
    // (CameraCatalog), sem enumerar nada; telas: lidas agora (é rápido).
    Q_INVOKABLE QVariantList devices(int kind) const;
    // A câmera que o formulário escolhe sozinho: a primeira que nenhum input do projeto usa (com
    // duas placas iguais, o diálogo já abre na que está livre). Sem câmeras: vazio.
    Q_INVOKABLE QString freeCamera() const;
    // O tipo pode trazer som (aba Áudio mostra os controles).
    Q_INVOKABLE bool hasAudio(int kind) const;
    // O tipo tem enquadramento (Ajustar, Preencher...) no topo da aba Posição.
    Q_INVOKABLE bool frameFitSupported(int kind) const;
    // [{id, width, height}] das resoluções que a câmera `device` aceita, sempre começando pela
    // automática (id "auto", 0×0). Câmera vazia ou desconhecida: só a automática.
    Q_INVOKABLE QVariantList cameraResolutions(const QString &device) const;
    // A resolução que vale para `wanted` na câmera `device`: ela mesma se o aparelho a aceita,
    // senão "auto" (CameraResolution::effective). A tela mostra esta, nunca a gravada.
    Q_INVOKABLE QString effectiveResolution(const QString &device, const QString &wanted) const;
    // Id do enquadramento gravado nas configurações; ausente ou desconhecido: "fit".
    Q_INVOKABLE QString frameFitOf(const QVariantMap &settings) const;

    // O idioma mudou: os nomes e motivos dos tipos (e o número das câmeras repetidas) precisam
    // ser lidos de novo.
    void retranslate();

signals:
    void kindsChanged();
    void placementPresetsChanged();
    void lastErrorChanged();
    void inputAdded(int inputId);

private:
    bool accept(Input &input, const QVariantMap &draft);
    static void keepSecret(Input &input, const Input &current, const QVariantMap &draft);
    QString problemWith(const Input &input) const;
    static QString presetName(const QString &key);
    QStringList supportedResolutions(const QString &device) const;
    QVariantMap engineSettings(const Input &input) const;
    bool affectsSource(const Input &before, const Input &after) const;
    static int firstFreePort(int from, const QList<Input> &inputs);
    void applyInPlace(const Input &before, const Input &after);
    void forgetReferencesTo(InputId removed);
    void setLastError(const QString &error);

    QPointer<Engine> m_engine;
    InputModel *m_inputs = nullptr;
    SwitcherController *m_switcher = nullptr;
    OverlayController *m_overlays = nullptr;
    CameraCatalog *m_cameras = nullptr; // filho
    const InputSecrets *m_secrets = nullptr;
    std::function<NewInputAudio()> m_newInputAudio;
    QString m_lastError;
};

} // namespace fourclip
