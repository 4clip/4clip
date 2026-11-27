#pragma once

#include "InputId.h"

#include <QList>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantMap>

// Contrato entre o 4clip e os plugins. Ver docs/plugins/SISTEMA-DE-PLUGINS.md.
// Tudo aqui é dado simples (strings, mapas, ids): o mesmo contrato poderá ser levado por
// WebSocket para plugins em processo separado.
namespace fourclip::plugin {

// Sobe quando um plugin feito antes deixa de funcionar. 2: o canal dos plugins instalados
// (PluginBridge.rep) mudou com página web, QML do pacote e controlador; um plugin feito com o
// SDK da versão 1 nem conecta, então o manifesto dele (apiMax 1) é recusado na instalação e,
// se já estava instalado, aparece como "Feito para outra versão do 4clip".
inline constexpr int ApiVersion = 2;

// Um evento que o plugin publica (PluginHost::publishEvent) e que chega aos webhooks e à API.
// Só sai o que o plugin declarou no manifesto, e só enquanto ele está ativo.
struct Event
{
    QString name;  // "hymn.changed": nome técnico, minúsculas com ponto; contrato público
    QString label; // "Hino ou estrofe mudou" (traduzido)
    QString when;  // "Quando o hinário troca de hino ou de estrofe." (traduzido)
    QString group = QStringLiteral("church"); // grupo da tela de webhooks: "church" (Igreja)…
    QVariantMap example; // `data` de exemplo, como sairia de verdade
};

struct Manifest
{
    QString id;          // "br.com.meuhinario": estável, vai no preset
    QString name;        // nome da marca, sem tradução
    QString version;     // "1.0.0"
    QString vendor;
    QString description; // já traduzida
    int apiVersion = ApiVersion;
    QStringList permissions; // "network:meuhinario.com.br", "secrets", "storage"
    QList<Event> events;     // eventos que o plugin publica (vazio: nenhum)
};

// Um tipo de input oferecido pelo plugin no "Adicionar input".
struct InputType
{
    QString typeId;   // "hymnal": estável, vai no preset
    QString name;     // "Hinário" (traduzido)
    QString category; // "Plugins"
    QString hint;     // linha curta sob o nome no diálogo
    QUrl formQml;     // formulário de criação (recebe `draft` e `controller`)
    QUrl tabQml;      // aba própria no painel de propriedades (recebe `inputId` e `controller`)
    // Ações que o cartão da grade mostra, em ordem. Ids registrados com registerAction.
    QStringList cardActions;
    QString nextAction;     // usado pelas setas → / ← quando o input está no ar
    QString previousAction;
    // Volta ao começo (o botão "Reiniciar" ao lado das setas, FirstItem da API). Vazio: o input
    // não tem começo para onde voltar. Acrescentado sem mudar ApiVersion; vai pela ponte.
    QString firstAction;
    // O plugin desenha a prévia do "Adicionar input" (FourclipPlugin::showDraft). false: a prévia
    // do diálogo mostra um aviso no lugar ("a imagem aparece no cartão depois de adicionar").
    // Acrescentado sem mudar ApiVersion; os plugins instalados (processo separado) ainda não
    // levam prévia pela ponte.
    bool draftPreview = false;
    // Controles sob a prévia do "Adicionar input" (recebe `form` e `controller`), ex.: as setas
    // de estrofe do Hinário. Vazio: nada. Acrescentado sem mudar ApiVersion; não atravessa a
    // ponte dos plugins instalados (como draftPreview), então fica vazio para eles.
    QUrl draftControlsQml;
    // Consulta (FourclipPlugin::query) com o que um input deste tipo põe na Programação (hinos da
    // fila). Recebe {"input": id}; responde {"cues": [{key, label, action, params}]}. A ação é
    // do próprio plugin e roda com FourclipPlugin::runActionWith só ao levar o item ao ar (nunca no
    // preview). Vazio: nenhuma. Acrescentado sem mudar ApiVersion; não atravessa a ponte dos
    // plugins instalados (como draftControlsQml).
    QString rundownCuesQuery;
};

// Uma ação que atalhos, gatilhos e a API podem disparar.
struct Action
{
    QString id;    // "meuhinario.next": estável, vai em atalhos e gatilhos
    QString label; // "Meu Hinário › Próxima tela" (traduzido)
    // Nome curto para botões. O cartão da grade (PluginCardActions.qml) desenha "first" ⏮
    // (Reiniciar), "previous" ‹, "next" ›, "toggle" ▶︎ ■, "play" ▶︎, "stop" ■, "search" Buscar, "plus" +1 e "open" Abrir;
    // outro nome aparece como "•" (vale para atalhos e a API, que só mostram o rótulo).
    QString icon;
    // Parâmetros que a ação exige ("value", "number"…), lidos por FourclipPlugin::runActionWith.
    // Com algum, a ação só vale pela API: atalhos e gatilhos não têm como mandá-los.
    QStringList parameters = {};
    // A API do 4clip (função PluginAction, de outro aparelho) pode dispará-la. Fica false para
    // o que só faz sentido na frente do computador (abrir janela) e, por padrão, nas ações dos
    // plugins instalados: o plugin decide o que expõe à rede.
    bool remote = false;
};

// Página web que um input do plugin mostra no lugar do quadro (fonte web local, como o
// panel.html do Meu Hinário). `url` só em http://127.0.0.1:<porta>/, com a permissão
// "localServer" (o servidor local do plugin; a porta não é conferida). Página transparente deixa
// ver o que está por baixo (lower third); a própria página pinta o fundo quando quer um. Mande
// também o quadro (setInputFrame): é o que fica se o plugin for desativado.
struct WebPage
{
    QUrl url; // vazia: volta ao quadro (setInputFrame)
    QSize size = QSize(1920, 1080);
    bool transparent = true;
};

// O rascunho do diálogo "Adicionar input" de um tipo do plugin (FourclipPlugin::showDraft). Ainda não
// é input: não tem id de input nem está no preset.
struct Draft
{
    int id = 0;        // muda a cada rascunho novo; volta em PluginHost::setDraftFrame
    QString typeId;    // o tipo (InputType::typeId)
    QVariantMap state; // o "state" que o formulário montou, como o input receberia
};

// Um input do plugin no projeto aberto.
struct InputRef
{
    InputId id = NoInput;
    QString name;
    QString typeId;
    QVariantMap state; // o que o plugin guardou com setInputState
};

} // namespace fourclip::plugin
