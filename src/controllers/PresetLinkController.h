#pragma once

#include <QObject>
#include <QPointer>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace fourclip {

class PresetsController;

// Links `fourclip://open?preset=<nome>` (botão "Entrar ao vivo" do painel da igreja): decide o que
// o link abre. Sempre traz a janela para frente; abre o preset com esse nome dentre os recentes
// se ele não for o que já está aberto; nome ausente, desconhecido ou malformado mostra a tela de
// presets. Com algo no ar o preset não é trocado por link: quem troca é o operador.
// `fourclip://show` (volta do Meu Hinário depois de autorizar) só traz a janela para frente.
class PresetLinkController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    enum class Outcome {
        Ignored,     // não é um fourclip://open nem fourclip://show
        Shown,       // fourclip://show: só a janela veio para frente
        Opened,      // o preset pedido foi aberto
        AlreadyOpen, // o preset pedido já era o aberto
        ShowPresets, // sem preset para abrir: a tela de presets aparece
        KeptOnAir,   // no ar: o preset aberto ficou
    };

    struct Parts
    {
        PresetsController *presets = nullptr;
        std::function<bool()> onAir; // transmissão, gravação ou saída externa ligada
    };

    explicit PresetLinkController(Parts parts, QObject *parent = nullptr);

    Outcome open(const QUrl &url);
    // Caminho do preset recente com esse nome (sem diferenciar maiúsculas; o mais recente
    // primeiro). Vazio se nenhum tem.
    QString pathForName(const QString &name) const;

signals:
    // A janela principal deve aparecer na frente das outras.
    void activationRequested();
    void presetsRequested();
    void presetOpened(const QString &path);
    // O link pediu uma troca que não foi feita; o operador precisa saber o motivo.
    void refused(const QString &message);

private:
    Outcome openNamed(const QString &name);
    Outcome showPresets();

    QPointer<PresetsController> m_presets;
    std::function<bool()> m_onAir;
};

} // namespace fourclip
