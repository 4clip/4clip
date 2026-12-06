# Plugin Meu Hinário — desenho

Estado: desenho aprovado em 17/11/2026; primeira implementação em 18/11/2026; pendências
fechadas em 23/11/2026 (ver "Implementação atual" no fim). Depende do
[sistema de plugins](SISTEMA-DE-PLUGINS.md). Projeto do Meu Hinário (Laravel):
`~/Projects/meuhinario`, do mesmo autor; pode receber mudanças para atender o 4clip.

## Ideia

Quem ativa o plugin e entra na sua conta do Meu Hinário passa a ter, no 4clip, um tipo de input
**Hinário**. Nele o operador busca um hino, navega pelos hinários e **apresenta**: o input passa
a mostrar a letra, tela por tela, com o mesmo visual configurado no Meu Hinário. Avançar,
voltar, apresentar e parar ficam **no próprio input** (cartão, atalhos, gatilhos), como em
Slides e Lista. O 4clip continua sem saber o que é um hino: tudo isso mora no plugin.

## Decisões tomadas com o usuário

1. **Controles no input**, como Slides/Lista: ‹ anterior, próxima ›, apresentar/parar. Nada
   de clicar nas laterais do quadro.
2. **A busca não vai ao ar.** Buscar, trocar de hinário e montar a fila acontecem fora do
   quadro (aba do painel de propriedades e janela "Hinário"). O input só mostra a letra.
3. **Pode faltar internet** durante o evento: tudo o que foi preparado funciona offline.
4. **Login obrigatório** na conta do Meu Hinário (gratuito), porque as configurações de
   apresentação vêm da conta.
5. **Visual = configuração de apresentação do Meu Hinário**, e o operador escolhe qual
   configuração cada input usa (uma num evento, outra em outro).
6. **Telão e transmissão com configurações diferentes ao mesmo tempo**, sincronizados.
7. **Desenho pelo `panel.html` do Meu Hinário** numa fonte web local (obs-browser), em vez de
   reimplementar o estilo no 4clip.
8. **Plugin compilado junto com o 4clip** pelo contrato `FourclipPlugin`; login por **código no
   navegador** (device flow); cache local em SQLite.

## Conceitos

| Conceito | O que é | Onde vive |
|---|---|---|
| Conta | Usuário do Meu Hinário + token | token no cofre do sistema (`readSecret`/`writeSecret` do host) |
| Biblioteca local | Hinários, hinos e configurações de apresentação em cache, com imagens de fundo | `plugins/br.com.meuhinario/library.sqlite` |
| **Apresentação** | O que está sendo cantado: fila de hinos do evento, hino atual, tela atual, letra visível ou oculta | `state` no preset (por id), compartilhada entre inputs |
| **Input Hinário** | Uma "janela" para uma apresentação, com **uma configuração de apresentação** | `Input` com `kind = Plugin`, `type = "hymnal"` |
| Configuração de apresentação | Cor, fonte, fundo, caixa, linhas por tela, "letras sobre câmera" (lower third) | conta do Meu Hinário (`hymn_presentation_settings`) e cache |

Separar **apresentação** de **input** é o que permite o cenário do item 6: dois inputs
("Hinário · Telão" com *Projeção completa* e "Hinário · Câmera" com *Letras sobre câmera*)
apontam para a mesma apresentação. Avançar em qualquer um avança os dois. O telão recebe o
primeiro por uma saída externa (`OutputSource::ofInput`, já existe); a transmissão leva o
segundo como overlay por cima da câmera. Nenhum conceito novo de roteamento no 4clip.

Um preset tem, por padrão, **uma** apresentação; criar outra é exceção (dois palcos).

## O que o plugin registra no 4clip

- **Tipo de input** `hymnal` ("Hinário", categoria "Texto e apresentação" no trilho do
  "Adicionar input").
- **Controles do cartão:** ‹ (tela anterior), › (próxima), ▶/■ (apresentar/parar) e a linha de
  estado "Hino 15 · 2/6" ou "Parado". Parado: a letra some e o fundo da configuração continua
  (lower third fica transparente).
- **Ações** (atalhos, gatilhos, API e celular):

  | Id | Ação |
  |---|---|
  | `meuhinario.next` / `meuhinario.previous` | próxima / tela anterior (no fim do hino, para; não pula de hino) |
  | `meuhinario.present` / `meuhinario.stop` / `meuhinario.toggle` | mostrar / ocultar a letra (o fundo da configuração continua) |
  | `meuhinario.nextHymn` / `meuhinario.previousHymn` | próximo / anterior hino da fila, na primeira tela |
  | `meuhinario.first` | volta à primeira tela do hino |
  | `meuhinario.openWindow` | abre (ou fecha) a janela Hinário |
  | `meuhinario.stanza` (`value`) | só API: estrofe N (1 = primeira, sem contar o refrão) ou `chorus`; mostra a letra |
  | `meuhinario.open` (`number`, `hymnal`) | só API: apresenta o hino pelo número (como "Apresentar" na janela) |
  | `meuhinario.queueAdd` (`number`, `hymnal`) | só API: põe o hino no fim da fila |
  | `meuhinario.queueRemove` (`index`) | só API: tira da fila a posição `index` (0 = a primeira); o hino aberto não sai |
  | `meuhinario.queueMove` (`from`, `to`) | só API: leva o hino da posição `from` para a `to` (mesma posição, dentro da fila: dá certo sem mudar nada) |
  | `meuhinario.cue` (`hymn`) | só Programação (não vai para a API): abre o hino `hymn` (id) na apresentação do input ao levar o item ao ar |

  As cinco últimas pedem parâmetros (`HymnCommands`): o hino é procurado pelo número no cache
  deste computador (sem internet), no hinário pedido (nome, título ou id, `HymnalFilter`) ou, sem
  ele, no do hino atual e depois no primeiro do repertório que tem o número; a posição da fila é
  a do `state.hymnal.queue` da apresentação (`PresentationHub::removeFromQueueIn`/`moveInQueueIn`).
  Na API do 4clip viram `HymnStanza`, `HymnOpen`, `HymnQueueAdd`, `HymnQueueRemove`,
  `HymnQueueMove` (ver [API.md](../API.md#hinário-meu-hinário)).
- **Consulta `meuhinario.search`** (só API, função `HymnSearch`; não é ação, não muda nada): o
  plugin responde por `FourclipPlugin::query` com `{"results": [{"hymnal", "number", "title"}]}`.
  Parâmetros (texto): `query`, `hymnal` (opcional, como acima), `limit` (padrão 20, máximo 50).
  `HymnTitleSearch` procura no mesmo cache do `HymnOpen` (`LibraryStore::allHymns`), sem
  diferenciar maiúsculas nem acentos (`HymnSearch::normalize`, que delega a
  `plugincommon::SearchText::normalize`), por trecho do título e pelo
  número. Ordem: número igual, título que começa com o texto, título que contém o texto, número
  que começa com os dígitos; empate na ordem do repertório. O plugin corta o `limit` em 50. O
  índice (títulos já normalizados, sem as letras) fica em memória e só é refeito quando
  `LibraryStore::revision()` muda (toda gravação de hinários, pacotes ou hinos avulsos), para a
  busca a cada tecla não reler os pacotes do disco. Formato da resposta na API em
  [API.md](../API.md#hinário-meu-hinário).

  → / ← de fábrica já chamam próxima/anterior quando o input no ar é Hinário.
  "Apresentar" **não corta**: só muda o conteúdo do input; quem põe no ar é o switcher.
- **Aba "Hinário" no painel de propriedades:** configuração de apresentação do input,
  apresentação ligada, hino atual com ‹ Anterior / Próxima › e a posição ("Tela 2 de 6 · 1ª
  estrofe"), a lista de telas (clicar pula) e o botão "Abrir Hinário".
- **Janela "Hinário"** (trabalho fora do ar, janela solta ao lado do switcher): hinários,
  busca, favoritos e fila do evento. Detalhes em "Janela Hinário" abaixo.
- **Evento `hymn.changed`** (webhooks e API, ver [WEBHOOKS.md](../WEBHOOKS.md)): sai uma vez
  quando uma apresentação troca de hino ou de estrofe, com `{presentation, hymnal, number, title,
  stanza, stanzas, chorus, text, lines}` (`text` = primeira linha da estrofe, `lines` = a
  estrofe inteira) (`HymnEvents`; estrofe contada sem o refrão, `StanzaPosition`). Telas
  dentro da mesma estrofe, parar/mostrar, redesenho e abrir o preset não publicam.
- **Estado `hymnal` no `state` da API** (`HymnalState`, por `PluginHost::publishState`, a cada
  mudança da apresentação principal): o input dela, hino, estrofe, refrão, tela final, letra
  oculta e a fila. Os dados da fila vêm da memória (`KnownHymns`), não de reler os pacotes do
  disco a cada tela. Sem input Hinário no preset, a chave sai. As ações com parâmetros
  (`HymnCommands`) agem na apresentação do input pedido ou, sem input, na principal.
- **Página em Configurações › Plugins › Meu Hinário:** conta (entrar/sair), sincronização
  (última, agora), hinários offline e espaço usado.
- **Pacote só quando mudou:** o 4clip manda `If-None-Match: "<checksum guardado>"` no
  `GET /api/v1/hymnals/{id}/package`; o servidor responde `ETag: "<checksum do corpo>"` (forte)
  e `304` sem corpo quando casa, e o cache fica como está.
- **Sair da conta:** `DELETE /api/v1/tokens/current` com o token atual; aqui o token, o cache e
  a rodada de sincronização em voo (`LibrarySync::cancel`, respostas atrasadas ignoradas) somem
  na hora. Se o servidor não respondeu (sem rede ou erro dele; 401 conta como já revogado), a
  página avisa que o acesso deste computador continua valendo na conta e diz onde revogar
  (site do Meu Hinário › Minha conta › Dispositivos conectados) (`AccountService::notice`,
  some no próximo login).
- **Sessão expirada ou desconectada na conta (401 sem o operador pedir):** pode chegar pela
  sincronização automática no meio do evento. Só o token sai; hinos, configurações e a conta
  guardados ficam, então o hino no ar, a fila e a Programação não mudam. A página mostra "o
  acesso expirou ou foi desconectado; entre de novo para sincronizar" (`AccountService::notice`).
  Entrar com **outra** conta apaga o cache da anterior antes de sincronizar.

## Experiência do operador

Referências de estilo: [AddHymnal](../../design/mockup/AddHymnal.dc.html) (formulário
antigo) e [MobileHymnal](../../design/mockup/MobileHymnal.dc.html) (controle no celular).
Os mockups precisam ser **atualizados** antes da implementação da interface:

- **Adicionar input › Hinário:** mantém a faixa "Conectado ao Meu Hinário", a busca, a lista
  de resultados, as telas do hino e o "Preview ao vivo". **Sai** o bloco "Estilo da letra"
  (fonte, tamanho, fundo, linhas): no lugar, um seletor **Configuração de apresentação**
  com as da conta e a prévia dela. Entra **Apresentação**: "a mesma dos outros inputs Hinário"
  (padrão) ou "nova". O "Preview ao vivo" vem do plugin (`HymnDraftPreview`, por
  `FourclipPlugin::showDraft`): com primeiro hino, a primeira tela dele na configuração escolhida;
  sem, a tela atual da apresentação principal (ou nada, numa apresentação nova). Só lê as
  apresentações: a fila e o que está no ar não mudam até "Adicionar input". O único efeito é o do
  `HymnSource`: um primeiro hino fora do cache é buscado na rede (uma vez por rascunho) e fica no
  cache, mesmo se o input for cancelado. Sem internet, a prévia fica sem imagem ("Nada para mostrar ainda. Escolha ao lado o que o input vai mostrar; se já escolheu, confira a internet.") e o hino é buscado de novo quando a
  biblioteca muda (a conta sincronizou). É o quadro PNG, não o `panel.html`.
- **Estrofes no Adicionar input:** com primeiro hino, o formulário mostra "Hino N · ESTROFES"
  ("Clique para escolher a primeira tela") e, sob a prévia (`InputType::draftControlsQml` →
  `HymnalDraftControls.qml`), a posição ("2ª estrofe de 4 · com coro", ou "Coro") e as setas
  "Estrofe anterior" / "Próxima estrofe" (o coro conta como item, como na lista). Tudo grava só
  `state.firstVerse` do rascunho; a prévia redesenha a partir dela sem buscar o hino de novo
  (`HymnDraftStanzas`, `HymnDraftPreview`). Ao adicionar, o hino abre naquela estrofe com a letra
  visível (`Presentation::startHymnAt`; estrofe inválida: a primeira tela) e `firstVerse` some do
  state. Trocar de primeiro hino volta para a primeira tela. Sem primeiro hino, a prévia mostra a
  apresentação real e as setas ficam desabilitadas: o rascunho não anda a apresentação. Desvio do
  mockup: a posição fica numa linha acima das setas, não no cabeçalho da prévia (que é do 4clip).
- **Sem conta:** o formulário mostra só "Entrar no Meu Hinário" (código no navegador) e
  explica que as configurações de apresentação vêm da conta.
- **Cartão na grade:** igual ao de Slides, com ‹ › e ▶/■; miniatura real da letra.
- **Celular** (API): a aba Hinário do app 4clip Remoto controla as ações acima (fila, busca,
  próxima/anterior).

### Janela "Hinário"

É a mesa de trabalho do operador, **fora do ar**. Não é uma tela do 4clip nem um diálogo
modal: é uma janela solta, que fica aberta ao lado da janela principal enquanto o operador
corta, troca câmeras e usa atalhos.
Decidido com o usuário: **não modal** (`Window` do QML sem `modality`, nunca `Dialog`), como as
janelas de ferramenta do vMix; com ela aberta o switcher inteiro continua respondendo.

- **Como abre:** botão "Abrir Hinário" na aba Hinário do painel de propriedades; ícone de
  busca no cartão Hinário da grade (ao lado de ‹ ■ ›); clique no selo "Meu Hinário" da
  barra superior; atalho <kbd>⌥H</kbd> (ação `meuhinario.openWindow`, que também fecha).
  <kbd>Esc</kbd> com a janela em foco fecha.
- **Uma por apresentação:** abrir de novo só traz a mesma janela para a frente.
- **Lembra posição e tamanho** neste computador (`<pasta do plugin>/window.json`, não no
  preset). Só volta ao lugar guardado se o centro dele cai na **tela da janela principal** do
  4clip e o tamanho respeita o mínimo; senão abre centrada nela (`WindowPlacement`, em C++).
  Assim ela nunca abre no monitor que virou o telão. Quem opera com dois monitores de operação
  perde o "lembrar no outro monitor" até o host dizer ao plugin quais telas são saídas
  (decisão conservadora da revisão do lote).
- **O que tem:** hinários e favoritos, busca por número ou título, as estrofes do hino
  escolhido, "Apresentar agora", "Pôr na fila" e a fila do evento (ordenar, tirar, em
  `HymnalQueue.qml`). No pé, a faixa **No ar** (`HymnalLiveBar.qml`): o hino da apresentação
  principal com ‹ Anterior / Próxima ›, apresentar/parar e as telas numa fila horizontal (a atual
  marcada; clicar pula), para andar estrofe por estrofe como num input Slides sem sair da janela.
- **Uso típico:** antes do evento, abrir e montar a fila; durante, usar cartão e setas e
  voltar à janela só para buscar um hino fora do previsto.

No [protótipo](prototipo-meu-hinario.html), o passo 5 mostra a janela sobre a tela Ao vivo;
os quatro jeitos de abrir funcionam lá.

Textos genéricos do 4clip não falam de "culto": use "evento". Única exceção, pedida pelo usuário:
o nome do modelo "Culto" na tela de presets (a descrição dele segue com "evento"). O vocabulário
dentro do plugin segue o do Meu Hinário.

## Desenho da letra: `panel.html` numa fonte web local

O `public/panel.html` do Meu Hinário já é o contrato de apresentação comum da prévia web, do
desktop e da saída do vMix. O plugin leva **uma cópia versionada** dele (mais as fontes) nos
seus recursos, para funcionar sem internet.

- O plugin abre um **servidor local** (`localServer`: `127.0.0.1`, porta aleatória) e um
  caminho com token aleatório por input: `http://127.0.0.1:<porta>/<token>/`.
- O input pede ao host `PluginSourceSpec::WebPage { url, 1920×1080, transparent }`; no
  `ObsEngine` isso vira um `browser_source`.
- O `panel.html` já sabe receber estado por **WebSocket** em `<caminho>/ws` (modo que não é
  "browser" nem "preview"). O plugin envia a mensagem `state` do contrato atual:
  `type`, `session`, `revision`, `text`, `reference`, `hidden`, `style` (`lower-third` deixa
  o fundo transparente nesse modo), `background`, `backgroundImage`, `color`, `appearance`,
  `projection`.
- `backgroundImage` precisa casar com `/storage/...`: o servidor local serve as imagens do
  cache nesse caminho.
- `revision` só cresce; uma conexão nova recebe o estado atual na hora (sem piscar).
- Mudanças no `panel.html` do Meu Hinário passam pelo `scripts/sync-panel.mjs`; acrescentar
  ali a cópia para o plugin do 4clip (ou um pacote versionado) e registrar a versão no plugin.

**Divisão em telas:** a regra é a de `createSlides(lyric, linesPerSlide)` em
`resources/js/lib/presentation.ts` (refrão marcado por `*` na letra, `lines_per_slide` da
configuração). O plugin a reescreve em C++ e usa **os mesmos casos** de
`presentation.test.ts` como vetores de teste, para os dois lados nunca divergirem. Como cada
input pode ter `lines_per_slide` diferente, a apresentação guarda a posição como
**(hino, estrofe, parte)** e cada input converte para a sua tela; telão e câmera ficam na
mesma estrofe mesmo com quebras diferentes.

## Conta, sincronização e falta de internet

- **Login por código** (device flow): "Entrar no Meu Hinário" pede o código e, quando ele chega,
  abre o navegador sozinho em `meuhinario.com.br/dispositivo?code=…`, com o código preenchido; o
  código continua no cartão para conferir (e "Abrir de novo no navegador"). O pedido leva
  `client: "4clip"`: depois de "Autorizar", o site leva a pessoa a Minha conta (onde ficam os
  dispositivos conectados) e abre `fourclip://show`, que só traz o 4clip para frente. Quem tem
  login social também consegue. O token tem só as habilidades de leitura (`catalogue:read`) e
  validade longa com renovação.
- **Entrar com 4clip:** no login do Meu Hinário (inclusive o da página `/dispositivo`) há
  "Continuar com 4clip", ao lado de Google e Apple. Quem já está logado na conta do 4clip no
  navegador confirma uma vez e a conta do Meu Hinário é criada (ou, se a pessoa já estava
  logada lá, vinculada em Minha conta). O vínculo é pelo id da conta do 4clip, nunca pelo
  e-mail; e-mail que já tem conta no Meu Hinário precisa entrar nela e vincular. O plugin não
  muda: continua com o token do próprio Meu Hinário. Desenho e configuração:
  `docs/ENTRAR-COM-4CLIP.md` no repositório `4clip/conta`.
- **Biblioteca local** (`library.sqlite`): hinários marcados como offline vêm inteiros; hinos
  abertos, os da fila e os favoritos ficam sempre no cache. Configurações de apresentação e
  imagens de fundo sempre sincronizam.
- **Quando sincroniza:** ao entrar, ao abrir o 4clip, a cada 15 min com internet e pelo botão
  "Sincronizar agora". **Nunca durante uma apresentação em andamento** se isso mudar o
  texto no ar: hino editado no app atualiza na próxima vez que for apresentado.
  - O relógio é o `SyncSchedule` (criado no `activate`, chama `AccountService::sync`, que não
    faz nada sem conta nem com uma rodada em andamento).
  - **Texto no ar não muda:** a `Presentation` guarda a própria cópia do `Hymn`; o
    `redrawAll` depois da sincronização redesenha com essa cópia. O texto novo entra na
    próxima vez que o hino for aberto.
  - **Configurações mudam na hora:** cor, fonte e fundo vindos da sincronização são aplicados
    no próximo redesenho, mesmo com o hino no ar (como já acontecia ao sincronizar pelo botão).
- **Sem internet:** busca local (número e título normalizados) no cache; indicador discreto
  "Offline · sincronizado há 2 h". Nada no ar depende da rede.
- **Configuração apagada na conta:** o input mantém a cópia do cache e mostra o aviso
  "Configuração removida no Meu Hinário" no painel até o operador escolher outra.
  `LibraryStore::saveSettings` marca as que sumiram com `removed` (só no cache, com a imagem);
  `PresentationHub::settingFor` usa o id exato mesmo removido, mas a padrão e o primeiro da
  lista só entre as da conta; os seletores (`AccountService::settings`) não oferecem removidas.
  Se a configuração volta para a conta, perde a marca; sair da conta apaga tudo.

## Mudanças necessárias no Meu Hinário

1. **Device flow:** `POST /api/v1/device-codes` (gera código) e
   `POST /api/v1/device-codes/{code}/token` (o 4clip consulta até aprovar), mais a página web
   autenticada de aprovação. Dispositivo com nome "4clip · <computador>", revogável na conta.
2. **Pacote por hinário:** `GET /api/v1/hymnals/{id}/package` com todos os hinos visíveis ao
   usuário, `updated_at` e checksum, no molde de `/bible/versions/{v}/package`.
3. **Mudanças desde um cursor** (opcional na primeira versão): `GET /api/v1/hymns?since=` para
   não baixar o pacote inteiro de novo. Conversa com a sincronização planejada em
   `docs/sincronizacao-web-desktop.md`.
4. `GET /api/v1/presentation-settings` **já** traz `id`, `updated_at`, `appearance` e
   `lines_per_slide`; `.../{id}/image` já serve o fundo. Sem mudança.
5. O Laravel sabe do 4clip só pelo nome do dispositivo e pelo `client: "4clip"` do pedido de
   código, que decide o link de volta depois de autorizar (`fourclip://show`); cliente
   desconhecido ou ausente só vai a Minha conta.

## Vaga no modelo Culto

O modelo "Culto" (`src/core/templates/ChurchTemplate`) cria o input 9, "Letras" (lower third, aba
Louvor, no bloco Louvor do roteiro). Com o Meu Hinário ativo ao criar o preset, ele vira o input
Hinário do plugin (`br.com.meuhinario`, tipo `hymnal`, estado vazio, detalhe "Hinário · Meu
Hinário"), com o mesmo id, nome, abas e posição (`TemplatePluginSlot`, ver "Presets: modelos por
tipo de evento" em [ARCHITECTURE.md](../ARCHITECTURE.md)). Com o plugin desligado fica a lower third
comum. O plugin continua desligado na primeira vez: a vaga é para quem escolheu usá-lo.

Sem login nada quebra: o cartão mostra "Nenhum hino", o quadro vai só com o fundo (letra oculta) e
a aba mostra o cartão de login e "Abra a janela Hinário para buscar". `tst_mh_template` confere que
o id e o tipo citados em texto no core são os do plugin.

## Onde fica o código

```
plugins/meuhinario/
  app/       MeuHinarioPlugin (FourclipPlugin: registra tipo, ações, páginas), AccountService
             (conta + readSecret/writeSecret do host), PresentationHub (apresentações ↔ inputs),
             HymnCommands, HymnTitleSearch, HymnBrowser, SyncSchedule
  library/   MeuHinarioClient, DeviceLogin, LibraryStore (SQLite), LibrarySync, HymnSearch
  domain/    Slides (port de createSlides), Presentation, HymnQueue (fila), StanzaPosition,
             HymnFrame                             — lógica pura, com testes
  qml/       HymnalTab, HymnalWindow, HymnalForm, LoginCard, MeuHinarioSettings
```

O desenho da tela (`SlideRenderer`, `PanelMessage`, `Appearance`, `PresentationSetting`, `Slide`),
o transporte HTTP (`ApiTransport`, `NetworkTransport`), o `JsonFile`, a saída do input
(`FrameWriter`, `PanelServer`, `SlideOutput`) e o `panel.html` moram em `plugins/common`
(`fourclip::plugincommon`), divididos com o plugin Bíblia. O Meu Hinário os usa pelos mesmos nomes,
com declarações `using` em `domain/PanelAliases.h`, `library/TransportAliases.h` e
`app/OutputAliases.h`; o `MeuHinarioPlugin` passa a raiz `https://meuhinario.com.br` (ou
`FOURCLIP_MEUHINARIO_URL`) e o produto `MeuHinarioPlugin` do User-Agent ao `NetworkTransport`.

Regras do switcher continuam nos controladores do 4clip; o plugin não sabe o que está no ar
além do que o host conta para resolver "o input Hinário no ar". Nenhum código libobs no plugin.

## Testes

- `Slides`: vetores de `presentation.test.ts` (refrão, linhas por tela, linhas vazias, Unicode).
- `Presentation`: avançar/voltar nas pontas, próximo hino da fila, ocultar/mostrar,
  dois inputs com `lines_per_slide` diferentes ficando na mesma estrofe.
- `PanelMessage`: estado completo, `revision` crescente, transparente em lower third.
- `LibrarySync` com rede falsa: primeira carga, incremental, configuração removida, token
  expirado, sem internet, pacote 304 e cancelamento com respostas atrasadas.
- `AccountService` (`tst_mh_account`): seletores sem configurações removidas, sair revoga com o token antigo, sem rede esquece e avisa,
  token já expirado não avisa, sair no meio da sincronização deixa o cache vazio, 401 da
  sincronização mantém o cache, e o plugin ligado sincroniza no relógio sem mudar o hino no ar.
- Plugin no `FakePlugin`/host: ações chegam ao input certo; input de outro tipo é recusado.
- `HymnCommands` (`tst_mh_commands`): estrofe, abrir e pôr na fila pelo número, tirar e mover
  na fila (posições inválidas e o hino aberto recusados, o state acompanha), a consulta de busca.
- `HymnTitleSearch` (`tst_mh_titlesearch`): sem acento nem maiúsculas, ordem (número, começa,
  contém, prefixo do número), hinário, limite e o padrão/máximo do `limit`.
- Modelo (`tst_mh_template`): a vaga do Culto cita o id e o tipo do plugin.

## Etapas

1. **Pré-requisitos no 4clip:** fonte web local no motor e etapas 2–4 do
   [sistema de plugins](SISTEMA-DE-PLUGINS.md#etapas).
2. **Meu Hinário (Laravel):** device flow e pacote por hinário, com testes Pest.
3. **Conta e biblioteca:** login por código, `library.sqlite`, sincronização e busca local.
4. **Apresentação:** `Slides` em C++, `Presentation`, `PanelServer` com `panel.html`, input
   Hinário com cartão ‹ › ▶/■ e ações; uma configuração por input.
5. **Interface:** mockups atualizados (Adicionar input › Hinário, aba, janela, configurações)
   e QML do plugin.
6. **Telão + câmera:** dois inputs na mesma apresentação, conferido com saída externa e
   overlay ao mesmo tempo.
7. **Depois:** controle pelo celular pela API: **feito** (aba Hinário do app). Hinos da fila como itens da
   Programação: **feito** (ver "Implementação atual"). Bíblia: virou plugin próprio (abaixo).

## Em aberto

- Selo "Meu Hinário" na barra superior: sem mockup e sem ponto de extensão de barra para
  plugins; abrem a janela o ⌥H, a lupa do cartão e o botão da aba.
- `?since=` no pacote: o servidor já aceita (branch `take-pendencias`), mas o 4clip continua
  pedindo o pacote inteiro com `If-None-Match`; os pacotes já são condicionais e os hinos
  avulsos são poucos.

Decidido: a **Bíblia é um plugin próprio** (`br.com.meuhinario.biblia`, em `plugins/biblia`,
desenho em `docs/plugins/BIBLIA.md`), não parte deste. Um plugin não lê dados de outro, e a
Bíblia não precisa de conta: usa a API pública `/api/v1/bible/...` do Meu Hinário.

## Implementação atual (23/11/2026)

O que existe e o que mudou em relação ao desenho acima:

- **Meu Hinário (Laravel)**, commit `ad9adae` na `main`: login por código
  (`POST /api/v1/device-codes`, `POST /api/v1/device-codes/token`, página `/dispositivo`) e
  `GET /api/v1/hymnals/{id}/package`. Testes Pest. Na branch `take-pendencias` (ainda sem
  merge nem deploy): dispositivos conectados na conta (listar e revogar), limpeza agendada dos
  códigos e tokens vencidos, `ETag: "<checksum>"` com `304` e `?since=` no pacote do hinário,
  ETag no pacote da Bíblia. Deploy é manual.
- **Desenho da letra:** com o motor libobs e o obs-browser no pacote (`showsWebPages`), é o
  próprio `panel.html` do Meu Hinário numa fonte web local: `SlideOutput` pede ao host, uma
  vez por input, a página `http://127.0.0.1:<porta>/panel/<token>` (transparente, 1920×1080)
  do `PanelServer` (servidor local só em 127.0.0.1, porta do sistema, token aleatório de
  128 bits por input, permissão `localServer` no manifesto) e manda cada tela como a mensagem
  `state` (`PanelMessage`: texto, referência, oculto, estilo, fundo, imagem de fundo em
  `/storage/…` só a registrada, cor do refrão, `fontSize`, `appearance`) pelo WebSocket
  `/panel/<token>/ws`, com `session` por execução e `revision` crescente; uma conexão nova
  recebe o estado atual na hora. A cópia está em `plugins/common/resources/panel.html` (do commit
  `bac1e41` do Meu Hinário, licença MIT, mesmo autor), no alvo `fourclipplugin_common` por
  `qt_add_resources` (recurso `:/plugincommon/panel.html`); a fonte
  "classic" (VAGRundschrift) não vem junto, então `font=classic` cai para Arial. Sem a fonte de
  navegador (motor simulado, `FOURCLIP_WITH_BROWSER=OFF`) ou se o host recusar a página, fica o
  desenho em QPainter (`SlideRenderer`, imitando o `panel.html`): com a libobs, desenhado numa
  thread própria e mandado em memória (`FrameRenderQueue`, `PluginHost::setInputFrameImage`);
  no motor simulado, um PNG por tela (`FrameWriter`) via `PluginHost::setInputFrame`. O quadro
  sai também com a página: o host o guarda por baixo dela e volta a ele se o plugin for
  desativado. Testes: `tst_pc_panelmessage`,
  `tst_mh_panel` (servidor, página, WebSocket, input removido fecha a conexão) e o
  `tst_obsbrowser` do 4clip (o `panel.html` pintando o fundo pedido na libobs).
- **Cache:** arquivos JSON (`library/LibraryStore`), não SQLite. Token no Keychain
  (`plugin/br.com.meuhinario/token`), nunca no disco.
- **Catálogo sem conta:** a busca e os hinos públicos funcionam sem login; a conta traz os
  hinários pessoais e as configurações de apresentação.
- **Aba Hinário:** fica dentro da aba Geral do painel de propriedades (no lugar do formulário
  do tipo), não como aba separada.
- **Programação:** no "+ Adicionar" da Programação, sob o input Hinário, aparecem os hinos da
  fila da apresentação daquele input ("Hino 15 · Castelo forte"; com 2 ou mais, "Todos os N,
  em ordem"). O item guarda o input e o pedido (`RundownCue`: ação `meuhinario.cue`, `hymn`,
  rótulo) no preset; tirar o hino da fila não tira o item. O hino só abre **ao levar o item ao
  ar** (duplo clique, "Próximo", "avançar sozinho"), antes do Quick Play, na primeira tela com a
  letra visível; o clique (preview) não abre, porque a apresentação é compartilhada e o telão
  por saída externa mudaria sem o operador cortar. Se o hino já é o atual, visível e no meio da
  letra, nada muda; oculto (■) ou na tela final, recomeça visível (o roteiro repete o hino).
  Dois itens seguidos no mesmo input ("Todos os N"): o segundo só troca o hino no ar, sem
  transição do input para ele mesmo e sem perder o preview montado. Hino fora
  do cache ou plugin inativo: o item não vai ao ar e a Programação mostra um aviso. Consulta
  `meuhinario.rundownCues` (`InputType::rundownCuesQuery`), `app/HymnRundownCues`, teste
  `tst_mh_rundowncues`.
- **Estrofes no rascunho:** a prévia do "Adicionar input" lista as estrofes do primeiro hino e
  tem as setas sob o quadro (`HymnalDraftControls.qml` por `InputType::draftControlsQml`,
  `app/HymnDraftStanzas`); grava só `state.firstVerse` e o input abre ali
  (`Presentation::startHymnAt`). Ver "Estrofes no Adicionar input" acima; teste `tst_mh_draft`.
- **Estrofes como slides (27/11/2026):** ‹ › andam uma tela (as `lines_per_slide` da
  configuração; estrofe que cabe numa tela = uma estrofe por seta) em todos os lugares: cartão
  (ao passar o mouse), ← → do teclado, atalhos e gatilhos (`meuhinario.next`/`previous`), API
  (`NextItem`/`PreviousItem`), aba do input e faixa No ar da janela (`StanzaStepper.qml`). A
  regra de habilitar as setas é do domínio (`Presentation::canStep`: nas pontas não; com a letra
  oculta, a seta mostra) e chega ao QML por `inputView` (`canPrevious`/`canNext`); o input das
  setas da janela é `PresentationHub::mainInputId`. Na Programação o item do hino abre o hino ao
  ir ao ar; as estrofes andam pelas setas do input, não pelo "Próximo" da Programação (que é o
  próximo item do roteiro). Testes: `tst_mh_presentation` (`canStepFollowsTheEnds`),
  `tst_mh_hub` (`windowArrowsWalkTheMainPresentation`).
- **Reiniciar (27/11/2026):** ⏮ ao lado de ‹ › volta à primeira tela do hino
  (`meuhinario.first`, declarada como `InputType::firstAction`) no cartão, na barra sob o preview
  e o program, na aba do input, na faixa No ar da janela, na tecla Home e na API (`FirstItem`). Na
  prévia do "Adicionar input", "Reiniciar" escolhe a primeira estrofe (`HymnDraftStanzas::firstVerse`).
  Habilita só fora da primeira tela (`Presentation::canFirst` → `inputView.canFirst`). Testes:
  `tst_mh_hub` (`firstGoesBackToTheFirstScreen`), `tst_mh_draft`.
- **Tamanho da letra (27/11/2026):** o `font_size` da conta não é pixel. É a escala do editor do
  Meu Hinário: 450 (o padrão, "100%") vale 64 px num quadro de 1920; a saída dele
  (`Presenter.vue`) divide por 450/64 e limita a 24–120 px. O 4clip mandava o número cru
  (563 na "Letra pequena"), que o `panel.html` cortava no teto de 120 px: toda configuração saía
  no tamanho máximo. Agora `ApiJson::settingFromJson` converte para pixels (563 → 80 px, 800 →
  114 px) e o cache grava de volta na escala da conta. Teste `fontSizeIsConvertedToPixels`
  (`tst_mh_apijson`).
- **Nitidez (27/11/2026):** quadro PNG e `panel.html` saem na resolução do projeto
  (`PluginHost::frameSize`), não em 1920×1080 fixo; antes um projeto 4K ampliava a letra
  (borrada) e um de outra proporção a deformava (o quadro PNG é esticado no motor). Mudou a
  resolução, o plugin redesenha (`frameSizeChanged` → `redrawAll`) e a página é pedida de novo
  no tamanho novo (`SlideOutput`). Testes no `tst_mh_panel`. A prévia do "Adicionar input" segue a
  mesma regra (`plugincommon::FrameLook`, com o fundo transparente do rascunho por
  `PresentationHub::frameFor`): antes ela saía em 1920×1080 fixo e sem o fundo transparente
  (`tst_mh_draft`, `draftIsDrawnLikeTheInputOnAir`). A imagem de fundo é a da conta, sem
  reamostragem extra: uma imagem pequena (ex.: 800×1067) continua ampliada para cobrir o quadro.
- **Fundo transparente (27/11/2026):** o input Hinário tem o interruptor "Fundo transparente"
  na aba (`InputBinding::transparentBackground`, no preset, por input: o telão segue com fundo e a
  câmera sai vazada). Com ele, a cor de fundo não é pintada e a imagem de fundo da configuração
  passa pelo `plugincommon::BlackAsAlpha`: o alfa de cada pixel é o canal mais claro dele e a cor
  fica desmultiplicada, então o preto some e o esmaecimento da arte até o preto vira transparência,
  sem limiar nenhum (sobre preto, o resultado é idêntico ao original). O luma key foi testado pelo
  usuário e cortava o degradê em qualquer limiar (bordas serrilhadas, faixa virando retângulo): ele
  fica na aba Imagem para outros casos, mas o Hinário não depende dele. A imagem convertida é
  gravada uma vez em `frames/sem-preto/` e serve ao quadro PNG e ao `panel.html`, que recebe
  `background: "transparent"` (única mudança na cópia do `panel.html`: aceitar esse valor; levar
  ao Meu Hinário no próximo `sync-panel`). Testes `tst_pc_blackasalpha`, `tst_pc_renderer`,
  `tst_pc_panelmessage`, `tst_mh_hub`.
- **Barra sob o preview e o program (27/11/2026):** como em Slides e PDF, com um input Hinário no
  monitor a barra mostra ‹ 3 / 17 › (tela do hino) e as setas andam as telas. O plugin informa a
  posição a cada redesenho (`PluginHost::setInputPosition`, guardada nos papéis de sequência do
  `InputModel`); o `MediaController` mostra a barra (`pluginSteps`) e manda as setas para as ações
  próxima/anterior do tipo (`PluginActions::step`). No cartão a posição não aparece duas vezes: lá
  ficam os botões do próprio plugin. Testes `tst_mediacontroller`, `tst_pluginwebpages`, `tst_mh_hub`.
- **Parado:** só o fundo da configuração (cor e imagem); letra e referência somem e o lower
  third fica transparente. Travado nos testes `tst_pc_panelmessage` e `tst_mh_hub`.
- **Sincronização:** pacote condicional (`If-None-Match`/`304`, ver "O que o plugin registra"),
  a cada 15 min (`app/SyncSchedule`, intervalo injetável no construtor do plugin para o teste),
  cancelada ao sair da conta (`LibrarySync::cancel`) com o aviso `notice` quando o servidor não
  respondeu; 401 esquece só o token. Testes `tst_mh_librarysync` e
  `tst_mh_account`.
- **Configuração removida na conta:** fica no cache marcada como `removed`, com a imagem; o
  input não muda no ar e a aba Hinário avisa até o operador escolher outra
  (`tst_mh_librarystore`, `tst_mh_librarysync`, `tst_mh_hub`, `tst_mh_account`).
- **Janela lembrada:** `app/WindowPlacement` (`window.json` na pasta do plugin; centro na tela
  da janela principal, senão centrada nela), aplicada pelo `HymnalWindow.qml` ao abrir e
  guardada ao fechar; teste `tst_mh_windowplacement`. A coluna "Hinários" da janela é o
  `HymnalSidebar.qml`.
- **Código:** `plugins/meuhinario/{domain,library,app,qml,tests}`; testes `tst_mh_*` no
  `ctest`, mais `tests/tst_pluginregistry` para o núcleo.
- **Não conferido:** login real no navegador contra o servidor de produção (precisa da
  migration em produção), o quadro no motor libobs (testado no motor simulado e no
  `FakeEngine`), e o hinário real (hinos da conta) pelo `panel.html` no 4clip.app: o caminho foi
  testado com um estado escrito à mão.
