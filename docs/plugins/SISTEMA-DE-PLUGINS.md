# Sistema de plugins do 4clip — desenho

Estado: desenho aprovado em 17/11/2026; contrato e plugins compilados junto implementados em
18/11/2026. Plugins instaláveis (processo separado, pacote assinado) e cliente da loja
implementados em 18/11/2026 (ver "Implementação dos plugins instaláveis"). Primeiro
cliente: o plugin do Meu Hinário ([MEU-HINARIO.md](MEU-HINARIO.md)). Corresponde à etapa 6 do
roteiro em [ARCHITECTURE.md](../ARCHITECTURE.md).

## Objetivo

Deixar que funcionalidades que não são do núcleo do switcher (hinário, Bíblia, placar,
integrações de terceiros) entrem no 4clip sem que o núcleo saiba delas. Um plugin pode:

- registrar **tipos de input** que aparecem no "Adicionar input", na grade e no preset;
- registrar **ações** que atalhos de teclado, gatilhos e a API podem disparar;
- oferecer **controles no cartão do input** (‹ ›, apresentar/parar), como Slides e Lista;
- oferecer **abas no painel de propriedades**, uma **página em Configurações** e, se precisar,
  uma **janela própria** (ex.: a busca do hinário);
- guardar **estado no preset** e **dados locais** (cache, segredos) num espaço só dele.

Um plugin **não** pode: falar com a libobs, chamar controladores do switcher diretamente,
ler dados de outros plugins ou decidir o que vai ao ar. O switcher continua sendo do operador.

## Formato: comparação e decisão

| Formato | Vantagens | Problemas |
|---|---|---|
| Qt plugin C++ dinâmico (`QPluginLoader`, `.dylib`) | Poder total, sem latência | Preso à mesma versão do Qt e do compilador; assinatura e notarização no macOS; um crash derruba o switcher no ar; licença GPL contamina o plugin |
| Só QML (pasta com `.qml` + JS) | Simples de distribuir | Sem SQLite, sem Keychain, sem servidor local; lógica em JS fora dos testes do 4clip; continua no mesmo processo |
| Processo separado (WebSocket/HTTP local) | Isolamento real; qualquer linguagem; licença livre; o crash do plugin não derruba o 4clip | Depende da API local; UI dentro do 4clip tem que ser declarativa ou web |
| Contrato C++ estático, compilado junto (primeira etapa, já feita) | Rápido de fazer; testável com o `FakeEngine`; sem ABI frágil | Não aceita plugins de terceiros sem recompilar; isolamento só por disciplina |
| **Processo separado com SDK Qt + Qt Remote Objects, QML no pacote (decisão de 18/11/2026)** | O mesmo contrato `FourclipPlugin`; crash do plugin não derruba o switcher; instala depois, pela loja; interface com os componentes do 4clip | Mais uma peça (o SDK); QML de terceiros roda no processo do 4clip e precisa de revisão |

**Decisão:** o contrato pequeno (`FourclipPlugin` + `PluginHost`) já existe e é **transportável**:
tudo o que passa entre plugin e host é dado simples (`QVariantMap`, ids, strings), sem
ponteiros para objetos do núcleo. A primeira etapa trouxe o Meu Hinário compilado junto. O
destino é **todo plugin, inclusive o Meu Hinário, instalado depois** como pacote `.4clipplugin`,
rodando em **processo separado** e distribuído pela loja ([LOJA.md](LOJA.md)); ver
"Plugins instaláveis". Plugin `.dylib` fica fora de vez: um crash derrubaria o switcher no ar e
o plugin ficaria preso à versão do Qt e do compilador do 4clip.

## Camadas

```
qml/                         cartão, painel e diálogos genéricos de plugin (PluginCardControls,
   │                         PluginPropertiesTab…) + QML que o próprio plugin fornece
App (src/app)                cria o PluginRegistry, entrega o PluginHost aos plugins ativos
   │
src/plugins/host/            PluginRegistry, PluginHost, PluginInputTypes, PluginActions
   │                         (controladores: regras de ativação, validação de ids, roteamento
   │                          de ações) — com testes
src/plugins/api/             SÓ cabeçalhos do contrato: FourclipPlugin, PluginHost (interface),
   │                         PluginManifest, PluginInputType, PluginAction, PluginSourceSpec
plugins/common/              biblioteca comum dos plugins do 4clip (fourclip::plugincommon):
   │                         fourclipplugin_render (desenho, Slide, PanelMessage, busca) e
   │                         fourclipplugin_common (HTTP, JsonFile, PanelServer, panel.html)
plugins/meuhinario/          o plugin: alvo CMake próprio que liga só em fourclip_plugin_api,
                             plugins/common e Qt
Engine                       ganha só capacidades genéricas (ex.: "fonte web local");
                             código libobs continua só em ObsEngine/src/obs
core/                        InputKind::Plugin + identificação do tipo de plugin no Input
```

A regra de dependência é reforçada pelo CMake: o alvo de um plugin liga em `fourclip_plugin_api`
(cabeçalhos + tipos de dados), na biblioteca comum `plugins/common` (que também só liga em
`fourclip_plugin_api` e Qt) e em Qt, **nunca** em `fourclipui` (núcleo e controladores) ou no motor.
Um `#include "controllers/..."` dentro de `plugins/` não compila.

## Contrato (versão 1)

Esboço; os nomes finais saem da implementação, mas a forma é esta.

```cpp
namespace fourclip::plugin {

constexpr int ApiVersion = 2;

struct PluginManifest {
    QString id;              // "br.com.meuhinario" — estável, vai no preset
    QString name;            // "Meu Hinário" (marca, sem tr)
    QVersionNumber version;  // versão do plugin
    int apiVersion = ApiVersion;
    QStringList permissions; // "network:meuhinario.com.br", "secrets", "localServer", "storage"
};

class FourclipPlugin {
public:
    virtual ~FourclipPlugin() = default;
    virtual PluginManifest manifest() const = 0;
    virtual void activate(PluginHost &host) = 0;  // registra tipos, ações, páginas
    virtual void deactivate() = 0;                 // solta tudo; o host remove os registros
};

class PluginHost {  // o que o 4clip oferece; implementado em src/plugins/host
public:
    virtual void registerInputType(const PluginInputType &type) = 0;
    virtual void registerAction(const PluginAction &action) = 0;
    virtual void registerSettingsPage(const QUrl &qml) = 0;
    virtual void registerWindow(const QString &id, const QUrl &qml) = 0;

    // Serviços com escopo do plugin (nada global):
    virtual PluginSecrets &secrets() = 0;       // SecretStore com prefixo "plugin/<id>/"
    virtual QString storagePath() const = 0;    // Application Support/4clip/plugins/<id>/
    virtual QNetworkAccessManager &network() = 0; // só hosts permitidos no manifesto
    virtual const QLoggingCategory &log() const = 0; // "fourclip.plugin.<id>"

    // Conversa com os inputs do próprio plugin:
    virtual void setInputSource(InputId input, const PluginSourceSpec &spec) = 0;
    virtual void setInputCardState(InputId input, const QVariantMap &state) = 0;
    virtual void setInputState(InputId input, const QVariantMap &state) = 0; // vai ao preset
};
}
```

### Tipos de input

`PluginInputType` descreve: `typeId` (`"hymnal"`), nome e categoria para o trilho do
"Adicionar input", ícone, o QML do formulário de criação, o QML da aba própria no painel de
propriedades e os **controles do cartão** (lista de ações: anterior, próxima, apresentar/parar)
com o estado mostrado (ex.: "Hino 15 · 2/5").

Os botões do cartão (`InputType::cardActions`, na ordem da barra) são desenhados pelo
`PluginCardActions.qml` a partir do `Action::icon` de cada ação: `previous` ‹, `next` ›,
`toggle` ▶︎ ■, `play` ▶︎, `stop` ■, `search` "Buscar", `plus` "+1" e `open` "Abrir" (os dois
últimos entraram com o [Placar](PLACAR.md): Casa +1, relógio, Visitante +1 e Abrir). Ícone
desconhecido aparece como "•"; ícone novo é uma linha no `glyph()` e outra no comentário de
`Action::icon` (`PluginTypes.h`).

No núcleo, um input de plugin é um `Input` comum com `kind = InputKind::Plugin` (acrescentado
**no fim** do enum) e, em `config`, `plugin` (id do manifesto), `type` (typeId),
`pluginVersion` e `state` (o `QVariantMap` que o plugin pediu para guardar). Abas Imagem,
Posição, Áudio, Camadas e Gatilhos continuam funcionando, porque são do `Input`.

**Plugin ausente ao abrir um preset:** o input é mantido intacto (o JSON volta igual ao
salvar), aparece na grade com o aviso "Plugin Meu Hinário não instalado" no mesmo padrão de
`MissingMedia`, e o motor recebe uma fonte vazia. Nunca se perde dado do preset por falta de plugin.

### Fonte de vídeo de um input de plugin

O plugin não desenha no motor. Ele descreve a fonte com `PluginSourceSpec`, e o
controlador repassa ao `Engine` como uma configuração comum de input:

| Spec | No motor | Uso |
|---|---|---|
| `WebPage { url, size, transparent }` | `browser_source` (obs-browser/CEF) no `ObsEngine`; placeholder no `SimulatedEngine` | Meu Hinário (`panel.html`) |
| `Image { file }` | igual ao input Imagem | plugins simples |
| `Text { SlideContent, estilo }` | igual ao Título | plugins simples |
| `Empty` | cena vazia transparente | estado inicial, plugin ausente |

A fonte web local é a **mesma capacidade** de que o input Navegador precisa: ela entra no motor
uma vez só e serve aos dois. O host só aceita `url` em `http://127.0.0.1:<porta>/`, de um
plugin com a permissão `localServer`. Para os plugins internos a porta não é conferida (rodam no
processo do 4clip: código de confiança, que já pode abrir qualquer porta local); para os de
processo separado o host aceita só a porta que ele mesmo reservou para o processo (ver "Página
web dos plugins instalados").

**Como ficou (WebPage):** o contrato tem `plugin::WebPage { url, size (padrão 1920×1080),
transparent (padrão true) }` e dois métodos novos no `PluginHost`, com padrão que recusa (sem
mudar `ApiVersion`): `showsWebPages()` (o motor tem a fonte de navegador; sem ela, o plugin
continua com `setInputFrame`) e `setInputWebPage(input, page) -> bool`. O `PluginContext` aceita
só inputs do próprio plugin, `http` em `127.0.0.1` com porta explícita e a permissão
`localServer` no manifesto; tamanho fora de 16–3840 vai ao limite; `url` vazia volta ao quadro.
O tamanho certo é o do projeto: `PluginHost::frameSize()` (padrão 1920×1080, sem mudar
`ApiVersion`) dá a resolução do vídeo, e `FourclipPlugin::frameSizeChanged()` avisa quando ela
muda; página e quadro em outro tamanho saem ampliados (borrados) ou deformados.
`PluginHost::setInputPosition(input, index, count)` (padrão ignora) põe a posição do input
(tela 3 de 17) na barra sob os monitores, com as setas indo a `previousAction`/`nextAction` e o
Reiniciar ⏮ a `firstAction` (opcional, também na tecla Home e na API `FirstItem`). Os plugins de
processo separado ainda recebem o padrão (a ponte não leva o tamanho).
O motor recebe um `BrowserSource` (`Engine::setInputWebPage`) e, no `ObsEngine`, põe o mesmo
`browser_source` do input Navegador por cima da imagem do plugin, que fica vazia; a página é
lembrada por input, com o plugin dono, e volta quando a cena é refeita; se outro preset usa o
mesmo id para outro plugin (ou outro tipo), a lembrança é esquecida (`PluginOutputs`). Desativar
o plugin tira as páginas dos inputs dele, que voltam ao último quadro: o Meu Hinário manda o
quadro também quando mostra a página, justamente para isso.

**Quadro em memória (06/12/2026):** `PluginHost::acceptsFrameImages()` e
`setInputFrameImage(input, QImage)` (padrão: false e ignora, sem mudar `ApiVersion`) levam o
quadro sem PNG: o plugin não grava arquivo e o motor não lê nada dentro do tick de vídeo
(`ObsFrameSource`, ver "Imagens paradas sem PNG" no ARCHITECTURE.md). O `PluginContext` aceita
quando o motor aceita (`Engine::supportsFrameImages`: a libobs sim, o simulado não), só nos inputs
do próprio plugin. O `plugincommon::SlideOutput` (Meu Hinário, Bíblia) desenha numa thread própria
(`FrameRenderQueue`) e usa isso quando pode; senão, o PNG de antes. Os plugins de processo
separado continuam com `setInputFrame` (o arquivo atravessa processos), lido em segundo plano pelo
motor. Testes: `tst_pluginwebpages`, `tst_pc_slideoutput`, `tst_bb_output`. Os plugins instalados (processo
separado) mandam página pela ponte desde 21/11/2026, só na porta que o 4clip reservou para eles
(ver "Página web dos plugins instalados"). Testes: `tst_pluginwebpages` (regras do host),
`tst_ext_hostbridge` (regras da ponte) e `tst_obsbrowser` (página de um servidor em 127.0.0.1 e
o `panel.html` do Meu Hinário no lugar do quadro, com a libobs). `Image`, `Text` e `Empty` como
spec continuam no desenho.

### Prévia do rascunho no "Adicionar input"

A coluna da direita do diálogo mostra o rascunho antes de existir input (ver "Prévia ao vivo do
Adicionar input" em [ARCHITECTURE.md](../ARCHITECTURE.md)). Num tipo de plugin, quem desenha é o
plugin, e só se ele oferece. Acrescentado sem mudar `ApiVersion`:

- `InputType::draftPreview` (padrão `false`): o tipo tem prévia. Sem ela, o diálogo mostra o
  aviso "Este plugin não mostra prévia aqui. A imagem aparece no cartão depois de adicionar.",
  sem chamar o plugin (nada pisca enquanto o operador mexe no formulário).
- `InputType::draftControlsQml` (padrão vazio): QML do plugin carregado sob a prévia
  (`PluginDraftControls.qml`, com `form` e `controller`), ex.: as setas de estrofe do Hinário.
  Só mexe no rascunho (`settings.state`); nada vai ao ar. Também não atravessa a ponte.
- `InputType::rundownCuesQuery` (padrão vazio): id de uma consulta (`FourclipPlugin::query`) com o
  que um input do tipo põe na Programação (ex.: os hinos da fila do Hinário). Recebe
  `{"input": id}` e responde `{"cues": [{key, label, action, params}]}`; `action` é uma ação do
  próprio plugin com parâmetros. O host (`PluginRundownCues`) descarta oferta sem `key`, sem
  `label` ou com ação não registrada, e roda a ação com `runActionWith(action, input, params)`
  **só ao levar o item ao ar**, antes do corte; `false` = o item não vai ao ar e a Programação
  avisa. Ação de um plugin no input de outro é recusada. Não atravessa a ponte.
- `FourclipPlugin::showDraft(Draft{id, typeId, state}) -> bool` (padrão `false`) e
  `FourclipPlugin::clearDraft()`: `state` é o que o formulário montou (`settings.state`), como o input
  receberia ao ser adicionado. O plugin desenha o que esse input mostraria e **não muda o
  switcher nem o próprio estado**: nenhum input, apresentação, fila ou o que está no ar. Caches de
  leitura do plugin podem ser preenchidos (o Meu Hinário guarda o hino buscado na rede, como na
  busca). Um rascunho novo substitui o anterior; `clearDraft` vem quando o diálogo fecha, a fonte
  do rascunho muda (o pedido seguinte vem depois do debounce de 300 ms; nome e aba não contam) ou
  deixa de ser do plugin.
- `PluginHost::setDraftFrame(draftId, imageFile)` (padrão: ignora): o quadro 16:9, como em
  `setInputFrame` (nome novo a cada quadro); pode vir dentro de `showDraft` ou depois (hino
  buscado na rede), e de novo enquanto o rascunho vale, quando o que ele mostraria muda. Vazio:
  nada a mostrar (o diálogo diz "Nada para mostrar ainda. Escolha ao lado o que o input vai mostrar; se já escolheu, confira a internet."), seja
  porque nada foi escolhido, seja porque o dado não veio (sem internet). Quadro de rascunho
  antigo ou de outro plugin é ignorado.

No 4clip: `PluginDraftRequests` (`src/plugins/host`, dentro do `PluginRegistry`, exposto ao
`DraftPreviewController` pela interface `PluginDrafts`) guarda o pedido atual com id novo a cada
rascunho e o plugin dono; desativar ou retirar o plugin encerra o pedido (`clearDraft` antes de
`deactivate`) e a prévia volta ao aviso de plugin sem prévia. O controlador
manda o quadro ao motor como imagem (`DraftPreview::frameSource`, `Engine::setDraftPreview`), a
mesma fonte temporária dos tipos nativos: fora do projeto, do ar e muda.

Só quadro, por enquanto: a página web (`setInputWebPage`) é de input de verdade, e a prévia do
Meu Hinário desenha o PNG (`FrameWriter`) também quando o motor tem obs-browser. Os plugins
instalados (processo separado) não levam `draftPreview`, `draftControlsQml`, `rundownCuesQuery`,
`showDraft` nem `setDraftFrame` pela ponte (`BridgeCodec`), então mostram o aviso e não oferecem
itens na Programação (ver [SDK.md](SDK.md)). Testes: `tst_plugindrafts` (registro, controlador e
`FakeEngine`), `tst_mh_draft` (Meu Hinário com `FakeHost`, estrofes do rascunho),
`tst_pluginregistry` (`draftControlsQml` na lista de tipos, `rundownCues` no `inputInfo`, ofertas filtradas, ação de
outro plugin recusada), `tst_rundowncueitems` (pedido só ao levar ao ar, recusa com aviso) e
`tst_mh_rundowncues` (hinos da fila do Meu Hinário).

### Ações (atalhos, gatilhos, API)

`PluginAction` = `{ id: "meuhinario.next", rótulo (tr), alvo }`. O alvo pode ser **um input do
tipo do plugin** (escolhido na tela de atalhos, como `TakeInput` hoje) ou **"o que está no
ar"** (o input de plugin no program ou, se não houver, no preview).

- `Shortcut::Action` ganha `PluginAction` com `pluginAction` (id) e `input`; `Trigger::Action`
  ganha o mesmo. Os ids são texto, então um preset com uma ação de plugin desativado continua
  válido; o `ShortcutRunner` só devolve `false` ("nada a fazer").
- Os atalhos existentes **→ / ← (próximo/anterior item)** passam a valer também para inputs
  de plugin que declararem `next`/`previous`: sem tecla nova para o operador aprender. A API
  (`NextItem`/`PreviousItem`) segue a mesma regra (`ItemStep`), sem olhar `Action::remote`: é a
  navegação das setas, com a permissão `inputs`. Do mesmo jeito, a tecla Home e `FirstItem` rodam
  a `firstAction` do tipo (Reiniciar), quando declarada; ela atravessa a ponte dos plugins
  instalados como `nextAction`.
- O host valida tudo o que vem do QML (id do input existe, é do tipo do plugin) antes de
  chamar o plugin, como já se faz com `InputId`.
- **Parâmetros (só API):** uma ação pode declarar `Action::parameters` (ex.: `{"value"}`); ela
  não aparece em atalhos e gatilhos (que não têm como mandá-los) e chega ao plugin por
  `FourclipPlugin::runActionWith(id, input, {"value": "2"})`, valores sempre texto. O padrão de
  `runActionWith` roda `runAction` sem parâmetros e recusa com eles (plugins antigos e os
  instalados seguem iguais). Na API: `PluginAction&action=<id>&<parâmetros>` (ver
  [API.md](../API.md#ações-de-plugins-pluginaction)); só os parâmetros declarados chegam.
- **Liberada para a API:** `Action::remote` (padrão `false`) diz se a API do 4clip, de outro
  aparelho, pode disparar a ação. O plugin marca só o que faz sentido de longe (o Meu Hinário
  libera tudo menos `openWindow`). Os plugins instalados ainda não mandam esse campo pela ponte,
  então as ações deles ficam fora da API.
- **Consultas (só API):** `FourclipPlugin::query(id, params) -> std::optional<QVariantMap>` responde
  a uma pergunta sem mudar nada (ex.: `meuhinario.search`, a função `HymnSearch`). Valores dos
  parâmetros sempre texto; o padrão devolve `nullopt` ("não conheço"), então foi acrescentado sem
  mudar `ApiVersion`. `PluginRegistry::query` pergunta aos plugins ativos e fica com a primeira
  resposta; nenhuma = a função responde `not_available`. Consulta não é ação: não aparece em
  `PluginAction`, atalhos nem gatilhos. Os campos da resposta vão ao lado de `ok` no resultado
  da função (`ApiResult::fields`), no WebSocket e no HTTP. Os plugins instalados (processo
  separado) ainda não respondem consultas pela ponte: ficam no padrão `nullopt`.

### Estado público (API)

`PluginHost::publishState(chave, mapa) -> bool`: o que o plugin quer mostrar no `state` da API,
sob a própria chave (ex.: `hymnal`), e como evento de mesmo nome quando muda. Chave com letras e
números começando por minúscula, nunca um campo do 4clip (`program`, `project`…:
`Services::isReservedStateKey`, ligado a `ApiState::isReservedKey`); `mapa` só com valores de JSON;
vazio tira a chave. Desativar o plugin tira o estado dele. Acrescentado sem mudar `ApiVersion`
(o padrão recusa); os plugins instalados (processo separado) ainda não publicam estado.

### No ar para a transmissão

`PluginHost::inputsOnAir()` devolve os inputs do plugin no program, nos overlays e no preview (o
que uma ação sem input deve preferir). `PluginHost::inputsLive()` devolve só program e overlays,
sem o preview: é o que a transmissão mostra e o que um selo vermelho de "no ar" deve usar (a
janela Placar). Acrescentado sem mudar `ApiVersion` (o padrão devolve vazio); os plugins
instalados (processo separado) ainda não recebem essa lista.

### Eventos (webhooks e API)

Um plugin pode avisar outros sistemas do que acontece nele (hino trocado, versículo mostrado).
Implementado em `src/plugins/api` e `src/plugins/host` (sem mudar `ApiVersion`: `publishEvent`
tem implementação padrão que recusa, e `Manifest::events` começa vazio).

```cpp
struct Event {
    QString name;        // "hymn.changed": minúsculas, números e "_", com ponto; contrato público
    QString label;       // "Hino ou estrofe mudou" (traduzido)
    QString when;        // "Quando o hinário troca de hino ou de estrofe." (traduzido)
    QString group = "church"; // grupo da tela de webhooks (Igreja); desconhecido vai para Igreja
    QVariantMap example; // `data` de exemplo
};
// Manifest::events: os que o plugin publica.
// PluginHost::publishEvent(name, data) -> bool
```

- **Só o declarado:** o host recusa (devolve `false` e registra no log) nome fora de
  `Manifest::events`, nome inválido (`EventName::isValid`, regra única com os webhooks), nome
  do próprio 4clip (`stream.started`, `trigger.fired`, `test`: `Services::isReservedEvent`, ligado
  pelo `AppController` a `WebhookEvents::isReserved`) e `data` que não vira JSON
  sem perda (texto, número finito, booleano, nulo, listas e mapas deles; nada de data, cor,
  tamanho…). Declarações inválidas ou repetidas são descartadas ao ativar.
- **Só ativo:** depois de `deactivate()` o host do plugin não publica mais, e os eventos dele
  saem do catálogo. Um nome declarado por dois plugins pertence ao primeiro ativo da lista.
- **Para onde vai:** o `PluginEventBridge` (src/app) leva os declarados ao catálogo dos webhooks
  (grupo da tela) e cada publicado aos webhooks que o assinam e aos clientes da API, com o
  **nome declarado** (o ponto separa dos eventos do switcher na API). O catálogo dos webhooks
  ainda ignora um nome do 4clip, como segunda barreira.
- **Quando publicar:** só quando o que o evento descreve mudou de fato (nunca a cada redesenho)
  e não ao abrir um preset: o estado que já estava não é novidade.
- Webhook que assina evento de plugin desativado continua salvo e aparece como indisponível
  (ver [WEBHOOKS.md](../WEBHOOKS.md#eventos-de-plugins)).
- Rótulos são traduzidos pelo plugin: ao trocar o idioma, o host relê o manifesto. Use
  `QT_TRANSLATE_NOOP("<Contexto>", ...)` com `QCoreApplication::translate("<Contexto>", ...)`
  (o Meu Hinário usa "MeuHinario"): um `tr()` local recebe do lupdate o contexto da classe e
  nunca acha a tradução.

### Interface

- **QML do plugin** é carregado de recursos do próprio plugin (`qrc:/plugins/<id>/…`) e
  recebe só o objeto de controle que o plugin expõe (ex.: `HymnalPanel`). Ele segue as mesmas
  regras do 4clip: `Theme`, `TButton`, `qsTr()`, `required property`, qmllint sem avisos.
- **Configurações › Plugins:** lista os plugins com versão, ligar/desligar e o botão da
  página de configuração do plugin. Desligar com inputs do plugin no ar pede confirmação.
- **Janela própria** (`registerWindow`): abre por botão no painel de propriedades, por atalho
  ou por menu; usada para trabalho fora do ar (busca, montagem de lista).

## Ciclo de vida e threads

1. `AppController` cria o `PluginRegistry` com a lista de plugins compilados
   (`BuiltinPlugins.cpp`) e lê em `QSettings` quais estão ativos.
2. Para cada ativo, verifica `apiVersion` e chama `activate(host)`. Plugin com versão
   incompatível não é ativado e aparece com o motivo em Configurações › Plugins.
3. Abrir preset: os inputs de plugin são entregues ao plugin do tipo (`inputAdded`,
   `inputRemoved`, `inputStateRestored`).
4. Desativar: `deactivate()`, o host remove tipos, ações e páginas; os inputs ficam como
   "plugin ausente".

Tudo roda na thread do Qt. Rede é assíncrona; trabalho pesado (SQLite grande, importação) vai
para `QThreadPool` dentro do plugin e volta por sinal enfileirado. **Nada pode bloquear a
thread da interface durante o evento.**

## Isolamento e segurança

Na fase de plugins compilados juntos, o isolamento é de **escopo**, não de processo:

- **Permissões no manifesto**, conferidas pelo host: hosts de rede, uso de segredos, servidor
  local, pasta de dados. Pedido fora da permissão falha e gera log.
- **Segredos** só pelo `PluginSecrets`, no Keychain com prefixo do plugin; nunca no preset,
  nunca em `QSettings`.
- **Servidor local** (`localServer`): só em `127.0.0.1`, porta aleatória, caminho com token
  aleatório por sessão; o host fecha ao desativar o plugin.
- **Sem acesso ao motor nem aos controladores**: o plugin só conversa com o host.
- **Falha de plugin** não muda o que está no ar: se o plugin parar de responder, a fonte
  fica no último quadro e o operador continua cortando normalmente.

Plugins de terceiros só entram **por processo separado** (abaixo), nunca compilados juntos.
No processo separado o host continua conferindo as permissões de tudo o que passa por ele
(segredos, servidor local, eventos, inputs). O que o processo faz por conta própria (rede,
disco) o 4clip **não consegue impedir**: isso é declarado no manifesto, mostrado na instalação e
conferido na revisão da loja.

## Versionamento

- `ApiVersion` inteiro. Mudança compatível (função nova com padrão) não muda o número;
  mudança incompatível aumenta. Está em 2: o canal dos plugins instalados (`PluginBridge.rep`)
  mudou (página web, QML do pacote, controlador), e um plugin feito com o SDK da versão 1 não
  conecta. Manifesto com `apiMax` 1 é recusado na instalação ("não funciona nesta versão do
  4clip"); já instalado, fica "Feito para outra versão do 4clip (API 1)" no cartão, em vez de cair
  e reiniciar sem motivo. A ponte (`BridgeRules::acceptsApi`) só aceita a versão atual.
- O preset guarda `plugin`, `type` e `pluginVersion` por input. O plugin é dono da migração
  do seu `state`: recebe a versão antiga e devolve o estado novo. O `ProjectSerializer` não
  interpreta o `state`.
- Ids de ação e de tipo são contrato público: nunca reaproveitar com outro significado.

## Plugins instaláveis (processo separado)

Mesmo contrato, outro transporte. O código do plugin quase não muda: o `MeuHinarioPlugin`
continua implementando `FourclipPlugin`; o que muda é quem fornece o `PluginHost`.

```
4clip (processo do switcher)                    Plugin (processo próprio)
PluginRegistry ── ExternalPlugin ◄── Qt Remote Objects (socket local) ──► SDK: RemotePluginHost
   (igual a um plugin interno)           réplicas dos controladores ◄──── FourclipPlugin do autor
QML do pacote ── só fala com as réplicas                                  controladores (QObject)
```

- **SDK** (`fourclip-plugin-sdk`, biblioteca Qt): `RemotePluginHost` implementa `PluginHost`
  mandando cada chamada ao 4clip; `runPlugin(argc, argv, plugin)` é o `main` do executável.
  O alvo `fourclip_plugin_api` atual vira a parte pública do SDK.
- **No 4clip:** `ExternalPlugin` implementa `FourclipPlugin` para o `PluginRegistry`, inicia e
  vigia o processo (`QProcess`), entrega um token de uma vez e o nome do socket local. O
  restante do 4clip não distingue plugin interno de externo.
- **Transporte: Qt Remote Objects** (já no Qt 6.12 do projeto). Os controladores que o plugin
  registra (`registerController`) ficam no processo do plugin e chegam ao QML do 4clip como
  **réplicas dinâmicas**: propriedades, sinais, métodos e modelos de lista
  (`QAbstractItemModelReplica`). Chamadas do host ao plugin (`runAction`, `inputsChanged`…)
  são métodos de um objeto remoto.
- **Quadro:** continua por arquivo PNG (`setInputFrame`), que já atravessa processos. A fonte web
  local (`setInputWebPage`) também atravessa, só com a porta que o 4clip reservou para o processo
  (ver "Página web dos plugins instalados").
- **Interface:** o QML vem **dentro do pacote** e é carregado pelo 4clip (fora de `qrc:`). Pode
  importar só `QtQuick`, `QtQuick.Controls`, `QtQuick.Layouts` e `FourclipUi` (Theme, TButton…); o
  controlador chega como réplica na propriedade `controller` (não há módulo `4clip.Plugin`). A
  lista é conferida pelo 4clip a cada início do processo (`PackageQml`) e na revisão da loja (ver
  "QML do pacote e controladores"). Plugins simples poderão dispensar QML: formulário
  **declarativo** no manifesto, desenhado pelo 4clip (ainda não feito).
- **Queda:** se o processo cair, o input fica no último quadro, o cartão mostra "Plugin
  reiniciando", e o 4clip reinicia o processo (até 3 vezes por minuto; depois avisa e para).
  Nada muda no ar.

### Pacote `.4clipplugin`

Zip assinado:

```
plugin.json               manifesto: id, nome, versão, faixa de ApiVersion, plataformas,
                          permissões, eventos, tipos de input, ações
bin/macos-arm64/<exe>     executável por plataforma (assinado e notarizado no macOS;
bin/windows-x64/<exe>.exe Authenticode no Windows)
qml/                      interface (opcional)
i18n/                     traduções .qm
icon.svg
SIGNATURE                 assinatura ed25519 da loja sobre o hash do conteúdo
```

### Instalação e atualização

- Instala em `Application Support/4clip/plugin-packages/<id>/<versão>/` (AppDataLocation; os dados
  do plugin ficam à parte, em `plugins/<id>`); versões ficam lado a lado e
  `plugin-packages/<id>/install.json` aponta a ativa (voltar atrás é trocar o ponteiro).
  `FOURCLIP_PLUGIN_PACKAGES_DIR=<pasta>` troca a raiz (capturas e testes).
- Configuração (QSettings): `plugins/allowUnsigned` (opção de desenvolvedor "Permitir plugins sem
  assinatura"), `plugins/trustedKeys` (chaves extras, `"<keyId>:<chave pública base64>"`) e
  `plugins/storeUrl` (endereço da loja; vazio = loja não configurada).
- **Pela loja** (Configurações › Plugins › Loja): baixa, confere sha256 e a assinatura com a
  chave pública da loja embutida no 4clip, mostra as permissões e instala.
- **De arquivo** (desenvolvimento): aceita pacote sem assinatura da loja, com aviso claro.
- **Atualização nunca com o plugin no ar:** o 4clip baixa e aplica quando nenhum input do
  plugin estiver no program; o operador vê "Atualização pronta".
- **Preset com plugin não instalado:** o cartão "Plugin X não instalado" ganha o botão Instalar.
- **Recolhida pela loja** (versão com defeito): o 4clip avisa e oferece a versão anterior.

### Implementação dos plugins instaláveis (18/11/2026)

Pastas e alvos (nenhum deles liga no `fourclipui`; o `fourclipui` liga neles):

| Pasta | Alvo | O que faz |
|---|---|---|
| `src/plugins/packages` | `fourclip_plugin_packages` | zip, `plugin.json`, hash do conteúdo, assinatura ed25519 (OpenSSL), instalação |
| `src/plugins/remote` | `fourclip_plugin_remote`, `…_bridge_source`, `…_bridge_replica` | `PluginBridge.rep` (Qt Remote Objects) e codificação dos tipos do contrato |
| `src/plugins/external` | `fourclip_plugin_external` | `ExternalPlugin` (um `FourclipPlugin` para o registro), canal, processo, reinício, regras do host |
| `src/plugins/sdk` | `fourclip_plugin_sdk` | `RemotePluginHost` e `runPlugin()` para quem escreve plugin ([SDK.md](SDK.md)) |
| `src/plugins/store` | `fourclip_plugin_store` | cliente da loja: catálogo, detalhes, download conferido |
| `src/plugins/ui` | (no `fourclipui`) | `ExternalPluginsController` (`App.externalPlugins`) e `PluginStoreController` (`App.pluginStore`) |
| `plugins/exemplo-externo` | `fourclip-plugin-exemplo` | plugin de exemplo `io.fourclip.exemplo` e o pacote `exemplo-externo.fourclipplugin` |
| `tools/pluginpack` | `fourclip-plugin-pack` | monta, assina e gera chaves de pacotes |

**Canal.** Para cada plugin ativo o 4clip abre um `QLocalServer` com nome aleatório (só o
usuário), inicia o executável sem shell, com ambiente mínimo (`PATH`, `HOME`, `TMPDIR`, `LANG`,
`FOURCLIP_PLUGIN_ID`, `FOURCLIP_PLUGIN_STORAGE`) e com a pasta da versão como diretório de trabalho, e
manda pela **entrada padrão** duas linhas: o nome do servidor e um token de 32 bytes em hex. O
canal de escrita fecha em seguida. O 4clip aceita uma conexão só, fecha o servidor, lê a
primeira linha (até 128 bytes, 5 s) e compara o token em tempo constante; só então o socket
passa ao Qt Remote Objects (`addHostSideConnection`). O plugin chama `hello(apiVersion)`;
antes disso tudo é ignorado. Do início do processo ao `hello` há o mesmo prazo (5 s): quem não
conecta, não manda o token ou não se apresenta é derrubado e conta como queda (RestartPolicy).

**O que o host confere** (`BridgeRules`, além do `PluginContext`): ação e tipo de input só se
declarados no `plugin.json`; `setInputFrame` só com arquivo existente dentro da pasta de dados
do plugin; segredos só com a permissão `secrets`; página web só com `localServer` e a porta
reservada; QML só da pasta `qml/` do pacote, com importações permitidas; inputs só do próprio
plugin; registro repetido depois de reiniciar substitui. As outras permissões
(`network:<host>`, `storage`) são declaradas e mostradas ao operador, mas o 4clip **não** impede o
processo de usar rede ou disco por conta própria.

**Página web dos plugins instalados (21/11/2026).** Com `localServer` no `plugin.json`, a
`PluginSession` reserva uma porta livre em 127.0.0.1 (`LocalServerPort`: o sistema escolhe, o
4clip fecha e entrega) e a passa ao processo em `FOURCLIP_PLUGIN_PORT` (`sdk::localServerPort()`); a
porta não é segredo, o token continua só na entrada padrão. `setInputWebPage` atravessa o
`PluginBridge` como mapa `{url, width, height, transparent}` e o `HostBridge` só aceita
(`BridgeRules::webPage`) input do próprio plugin, `url` vazia (volta ao quadro) ou
`http://127.0.0.1:<porta reservada>/…`, sem usuário/senha, até 2048 caracteres; depois disso o
`PluginContext` aplica as regras de sempre (motor com páginas, tamanho 16–3840).
`showsWebPages` vai como propriedade do canal. **Decisão:** restringir à porta reservada, e não a
uma lista declarada no `plugin.json`: uma lista seria escolhida pelo próprio plugin (e poderia
nomear a porta da API do 4clip, a do obs-websocket ou o servidor de outro plugin, que a fonte de
navegador do 4clip abriria no ar), enquanto a porta reservada é uma só, sorteada pelo 4clip, por
execução. Limite conhecido: entre o 4clip fechar a porta e o plugin abri-la, outro programa pode
ocupá-la; aí o plugin não abre o servidor e a página não carrega (o quadro continua). Conferir
quem escuta a porta (dono do socket) exigiria código por sistema e fica de fora.

**QML do pacote e controladores (21/11/2026).** `registerSettingsPage`, `registerWindow`,
`InputType::formQml` e `tabQml` atravessam como caminho relativo ao pacote (`qml/Aba.qml`). O
`HostBridge` resolve com `PackageQml`: só `.qml` existente dentro de `<pacote>/qml/` (caminho
canônico, sem `..`, `:`, `\` nem absoluto) e só se **todos** os `.qml`/`.js` da pasta importam
apenas `QtQuick`, `QtQuick.Controls`, `QtQuick.Layouts`, `FourclipUi` ou caminhos relativos seguros,
sem nenhum `qmldir` (um `qmldir` com `plugin` carregaria biblioteca nativa dentro do 4clip) e sem
links simbólicos; no máximo 200 arquivos de 512 KiB. Recusado, o registro fica sem a tela e o
motivo vai para o log do plugin. O controlador fica no processo do plugin: o SDK
(`ControllerHost`) abre uma **segunda conexão** no mesmo `QLocalServer`, com a linha
`<token> controllers`, e publica o objeto como fonte dinâmica do Qt Remote Objects (nome fixo
`controller`); o 4clip (`ControllerLink`, nó cliente nessa conexão) pega a réplica dinâmica e, já
inicializada, entrega ao `PluginContext` (`registerController`), que avisa o registro: as telas
do plugin recarregam com o `controller`. O `PluginChannel` aceita cada papel uma vez, um aperto de
mão por vez, e fecha o servidor quando os dois foram atendidos (sem controlador, o servidor fica
aberto até o fim da sessão, só para quem tem o token). Antes da ponte, token errado, papel
desconhecido ou repetido, atraso ou conexão fechada derrubam o processo (`rejected`). Depois da
ponte autenticada, uma conexão errada só é desligada e vai para o log: o plugin que está
funcionando não cai por isso. A página de configuração aparece no cartão do
plugin instalado (`PluginSettingsLoader`); janela, formulário e aba usam o mesmo caminho dos
internos (`PluginWindows`, `PluginInputForm`). O `.rep` mudou: plugin feito com o SDK anterior
precisa ser recompilado.

**Segurança do QML do pacote.** O QML roda no processo e no motor QML do 4clip. A lista de
importações (lida instrução por instrução, sem comentários: tab, `;` e quebra de linha não
escondem um import) e a proibição de `qmldir` e de qualquer link (de arquivo ou de pasta)
impedem código nativo e módulos com acesso a rede, disco ou web. O processo do plugin pode
escrever no próprio pacote a qualquer hora, então `PackageQml` confere a pasta inteira a cada
pedido (nada fica guardado) e o motor QML do 4clip tem o `PackageQmlGuard`
(`QQmlAbstractUrlInterceptor`, instalado no `main.cpp`): todo `.qml`/`.js` da pasta dos pacotes
é conferido de novo na hora de carregar, e o `qmldir` de um pacote nunca é lido (sem ele, a
linha "plugin" não carrega biblioteca nenhuma). Isso não isola o JavaScript: `XMLHttpRequest`, `Qt.openUrlExternally` e um `Loader` com
`source` remoto continuam disponíveis, e **`import FourclipUi` dá acesso ao singleton `App`** (o
switcher inteiro). Fechar isso pede um módulo só com os componentes visuais (`FourclipUi.Plugin`:
Theme, TButton, TSwitch, SettingsCard…, sem `App`) e um `QQmlEngine` próprio que recuse URLs
fora do pacote e de `qrc:/qt/qml/FourclipUi`; até lá a
regra é a revisão da loja, e pacote sem assinatura só roda com a opção de desenvolvedor.

**Ações** chegam ao plugin como sinal (`runActionRequested`) e o 4clip responde `true` sem esperar:
a thread da interface nunca espera o plugin. `inputsOnAir` vai como propriedade, atualizada em
`inputsChanged()` e antes de cada ação.

**Queda e reinício** (`RestartPolicy`): até 3 reinícios por 60 s; na 4ª queda o plugin fica
"Parou" com o motivo e só volta quando o operador o liga de novo. Enquanto reinicia, os inputs
do plugin mostram "Plugin reiniciando" e voltam ao último quadro: a página web que o processo
servia sai do input (a porta dele morreu), e o plugin reiniciado manda a página de novo. Desligar pede
`deactivateRequested` e mata o processo depois de um prazo curto, por `QTimer`. A sessão que está
saindo passa a ser filha da aplicação: trocar de versão ou desinstalar destrói o plugin logo
depois, mas o processo tem o prazo inteiro e a sessão se apaga quando ele termina. A única
espera do host é no destrutor ao sair do 4clip (até 1 s).

**Hash do conteúdo e `SIGNATURE`.** O hash é o sha256 de um texto com, para cada arquivo do
pacote menos `SIGNATURE` e `.DS_Store`, ordenado pelos bytes UTF-8 do caminho, as linhas
`<caminho>\n<sha256 hex do arquivo>\n`. `SIGNATURE` é JSON
`{"algorithm": "ed25519", "keyId": "...", "signature": "<base64>"}`, assinatura sobre os 32 bytes
do hash. Pacote com `SIGNATURE` inválida nunca instala. Sem `SIGNATURE`, o pacote é "sem
assinatura": só instala e só roda com a opção de desenvolvedor "Permitir plugins sem
assinatura" ligada; da loja, a assinatura é sempre obrigatória. A chave pública da loja ainda
não existe: a lista embutida está vazia (`TrustedPluginKeys`, `TODO(loja)`) e chaves extras
entram por `plugins/trustedKeys`.

**Ao abrir o 4clip** (`InstalledPlugins`): para a versão ativa de cada plugin, recalcula o hash
dos arquivos e compara com o `install.json` ("Os arquivos do plugin foram alterados depois da
instalação." impede de rodar) e confere de novo a assinatura dos assinados.

**Zip** (`ZipReader`): recusa caminho absoluto, `..`, `\`, `:`, nomes duplicados (como o disco
os vê), symlinks, criptografia, zip64, mais de 2000 entradas, entrada acima de 128 MiB, total
acima de 512 MiB e CRC ou tamanho que não conferem.

**Ainda não feito:** módulo `FourclipUi.Plugin` sem `App` e interceptador de URLs para o QML do
pacote (ver "Segurança do QML do pacote"); traduções `.qm` do QML do pacote; modelos de lista
(`QAbstractItemModelReplica`) no controlador; consultas, ações com parâmetros, `Action::remote`,
`publishState` e `inputsLive` pela ponte; conferir as importações já na instalação (hoje só ao iniciar o
processo); o Meu Hinário como plugin externo; o botão Instalar no cartão "Plugin X não instalado"; o link `fourclip://plugin/<id>`;
estatística de instalações e relatório de falhas (o 4clip não chama `POST /installs` nem
`/crash-reports`); apagar dados e segredos ao desinstalar (hoje ficam); distribuição do
executável do plugin com o Qt embutido e assinatura/notarização do sistema.

## Testes

- `PluginRegistry`/`PluginHost` com um `FakePlugin` em `tests/`: ativação, versão
  incompatível, permissões, remoção de registros ao desativar.
- Serialização: preset com input de plugin ausente volta idêntico ao salvar.
- `ShortcutRunner`/`TriggerController` com ação de plugin: alvo válido, inválido, plugin desligado.
- API `NextItem`/`PreviousItem` em input de plugin (`tst_apiitemsteps`): a regra das setas mora em
  `ItemStep` (src/controllers), usada pelo `ShortcutRunner` e pela `ApiFunctions`.
- Plugins instalados: `tst_ext_hostbridge` (página só na porta reservada, QML só do pacote,
  controlador com o nome combinado), `tst_ext_packageqml` (importações, `qmldir`, links),
  `tst_ext_channel` (segundo papel, papel repetido ou desconhecido), `tst_ext_externalplugin`
  (exemplo de verdade: réplica do `CounterController` com propriedade, NOTIFY e método; página
  do servidor local respondendo; sem `localServer`, sem página) e `tst_externalplugins` (pacote
  instalado: página de configuração do pacote, controlador e página no registro real).
- Eventos (`tst_pluginevents`, `tst_pluginwebhooks`): nome não declarado, dado que não vira
  JSON, plugin inativo, dono do nome; catálogo dinâmico e entrega de `hymn.changed`.
- Prévia do rascunho (`tst_plugindrafts`): tipo sem prévia, plugin que recusa, quadro tardio,
  de rascunho antigo ou de outro plugin, rascunho trocado, plugin desativado.
- Cada plugin tem seus próprios testes no mesmo `ctest`.

## Etapas

1. **Capacidade "fonte web local" no motor** (compartilhada com o input Navegador):
   libobs com obs-browser, `browser_source` no `ObsEngine`, placeholder no `SimulatedEngine`.
   Feito (ver "Como ficou (WebPage)" acima).
2. **Núcleo de plugins:** `src/plugins/api`, `PluginRegistry`, `InputKind::Plugin`,
   serialização com plugin ausente, Configurações › Plugins, `FakePlugin` e testes.
3. **Ações:** `PluginAction` em atalhos e gatilhos; → / ← valendo para inputs de plugin;
   controles genéricos no cartão.
4. **Interface do plugin:** abas de propriedades, página de configuração e janela própria
   carregadas do plugin.
5. **Meu Hinário** em cima disso ([MEU-HINARIO.md](MEU-HINARIO.md)).
6. **SDK e `ExternalPlugin`:** Qt Remote Objects, réplicas no QML, reinício do processo;
   o Meu Hinário vira o primeiro plugin externo e sai do `main.cpp` e do CMake do app (fica
   uma opção de build só para os testes).
7. **Pacote `.4clipplugin` e "Instalar de arquivo"** em Configurações › Plugins.
8. **Loja:** assinatura, catálogo, tela Loja no 4clip e atualização fora do ar
   ([LOJA.md](LOJA.md)).
