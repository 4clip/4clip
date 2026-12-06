#pragma once

#include "PluginTypes.h"

#include <QObject>

class QImage; // só QtCore aqui: quem chama setInputFrameImage já tem o QtGui

namespace fourclip::plugin {

// O que o 4clip oferece a um plugin. Cada plugin recebe o seu (escopo próprio de segredos,
// pasta e inputs). O plugin nunca fala com o motor nem com os controladores do switcher.
class PluginHost
{
public:
    virtual ~PluginHost() = default;

    virtual void registerInputType(const InputType &type) = 0;
    virtual void registerAction(const Action &action) = 0;
    // Página em Configurações › Plugins (recebe `controller`).
    virtual void registerSettingsPage(const QUrl &qml) = 0;
    // Janela própria do plugin (QML com raiz Window, recebe `controller`), criada pelo 4clip ao
    // ativar. Ela mesma decide quando aparece (ex.: `visible: controller.hub.windowOpen`).
    virtual void registerWindow(const QUrl &qml) = 0;
    // Objeto que o QML do plugin usa (formulário, aba, página, janela). O plugin é o dono.
    virtual void registerController(QObject *controller) = 0;

    // Pasta de dados só deste plugin (cache). Criada se não existir.
    virtual QString storagePath() const = 0;
    // Segredos no cofre do sistema, com prefixo do plugin. Nunca no preset.
    virtual QString readSecret(const QString &key) const = 0;
    virtual bool writeSecret(const QString &key, const QString &value) = 0;
    virtual void removeSecret(const QString &key) = 0;

    // Inputs deste plugin no projeto aberto, na ordem da grade.
    virtual QList<InputRef> inputs() const = 0;
    // Guarda o estado do input no preset (não recria a fonte no motor).
    virtual void setInputState(InputId input, const QVariantMap &state) = 0;
    // Quadro desenhado pelo plugin (PNG/arquivo de imagem 16:9) que o input mostra.
    virtual void setInputFrame(InputId input, const QString &imageFile) = 0;
    // O motor recebe o quadro em memória (setInputFrameImage). Sem isso, grave o PNG e use
    // setInputFrame. Acrescentado sem mudar ApiVersion: o padrão é false.
    virtual bool acceptsFrameImages() const { return false; }
    // O quadro já desenhado (QImage com alfa, de preferência ARGB32 premultiplicado e na
    // resolução de frameSize), sem PNG no meio: o 4clip não grava nem lê arquivo, e o vídeo não
    // espera a leitura. Desenhe fora da thread do Qt se quiser, mas chame daqui, como o resto do
    // PluginHost. Ignorado sem acceptsFrameImages. Acrescentado sem mudar ApiVersion: o padrão
    // ignora.
    virtual void setInputFrameImage(InputId input, const QImage &image)
    {
        Q_UNUSED(input)
        Q_UNUSED(image)
    }
    // Resolução do vídeo do projeto aberto (1920×1080, 1280×720, 1080×1920…). Desenhe quadros e
    // páginas nela: o motor encaixa a página inteira no quadro e estica o quadro PNG, então outro
    // tamanho sai borrado (ampliado) ou deformado (outra proporção). Muda com
    // FourclipPlugin::frameSizeChanged. Acrescentado sem mudar ApiVersion: o padrão é 1920×1080.
    virtual QSize frameSize() const { return {1920, 1080}; }
    // O motor desenha páginas web (fonte de navegador). Sem isso, o plugin continua com
    // setInputFrame. Acrescentado sem mudar ApiVersion: o padrão é false.
    virtual bool showsWebPages() const { return false; }
    // Página web no lugar do quadro (ver WebPage). false: recusada (input de outro plugin,
    // endereço fora de 127.0.0.1, plugin sem "localServer", motor sem páginas web).
    virtual bool setInputWebPage(InputId input, const WebPage &page)
    {
        Q_UNUSED(input)
        Q_UNUSED(page)
        return false;
    }
    // Quadro da prévia do "Adicionar input" do rascunho `draft` (Draft::id de
    // FourclipPlugin::showDraft): imagem 16:9, como em setInputFrame (nome novo a cada quadro). Vazio:
    // nada a mostrar (nada escolhido, dado que não veio da rede). Pode vir de novo
    // enquanto o rascunho vale, quando o que ele mostraria muda; de rascunho antigo é ignorado.
    // Nunca vai ao ar nem entra no preset. Acrescentado sem mudar ApiVersion: o padrão ignora.
    virtual void setDraftFrame(int draft, const QString &imageFile)
    {
        Q_UNUSED(draft)
        Q_UNUSED(imageFile)
    }
    // Linha curta no cartão da grade ("Hino 15 · 2/6").
    virtual void setInputStatus(InputId input, const QString &status) = 0;
    // Posição do input numa sequência que anda com as setas, como uma página de Slides (Hinário:
    // tela 3 de 17; `index` 0 = a primeira). A barra sob o preview e o program mostra
    // ‹ 3 / 17 › e as setas rodam InputType::previousAction/nextAction. `count` 0: sem posição
    // (a barra some). Acrescentado sem mudar ApiVersion: o padrão ignora.
    virtual void setInputPosition(InputId input, int index, int count)
    {
        Q_UNUSED(input)
        Q_UNUSED(index)
        Q_UNUSED(count)
    }
    // Inputs deste plugin que estão no ar, do mais importante ao menos: program, overlays, preview.
    virtual QList<InputId> inputsOnAir() const = 0;
    // Só os que a transmissão mostra agora: program e overlays, sem o preview (o vermelho de "no
    // ar" das telas). Acrescentado sem mudar ApiVersion: o padrão devolve vazio (plugins em
    // processo separado ainda não recebem esta lista; use inputsOnAir).
    virtual QList<InputId> inputsLive() const { return {}; }

    // Publica um evento declarado em Manifest::events para os webhooks e a API. `data` só com
    // valores de JSON (texto, número, booleano, nulo, listas e mapas deles). false: recusado
    // (nome não declarado, dado que não vira JSON, plugin inativo). Publique só quando o que o
    // evento descreve mudou de fato. Acrescentado sem mudar ApiVersion: o padrão recusa.
    virtual bool publishEvent(const QString &name, const QVariantMap &data)
    {
        Q_UNUSED(name)
        Q_UNUSED(data)
        return false;
    }
    // Estado público do plugin no "state" da API, sob `key` (ex.: "hymnal"; letras e números,
    // começando por minúscula; nunca um campo do 4clip, como "program"). Sai também como evento
    // `key` quando muda. `state` só com valores de JSON; vazio tira a chave. Chame a cada mudança
    // do que ele descreve. false: recusado. Acrescentado sem mudar ApiVersion: o padrão recusa.
    virtual bool publishState(const QString &key, const QVariantMap &state)
    {
        Q_UNUSED(key)
        Q_UNUSED(state)
        return false;
    }
};

} // namespace fourclip::plugin
