# Plugin Bíblia — desenho e estado

Estado: implementado em 23/11/2026 na branch `lote-hinario-biblia` (domínio, biblioteca, núcleo do
plugin e interface). Depende do [sistema de plugins](SISTEMA-DE-PLUGINS.md) e da biblioteca comum
`plugins/common`. Referência visual: `design/mockup/AddBible.dc.html`. O texto vem da API pública
da Bíblia do Meu Hinário (`~/Projects/meuhinario`, mesmo autor), **sem conta**.

## Ideia

Quem ativa o plugin (Configurações › Plugins) baixa uma ou mais versões da Bíblia uma vez e passa
a ter o tipo de input **Bíblia**: o operador digita a referência como o pregador fala ("Sl 23.1-3",
"Jo 3:16") ou busca por palavra, escolhe a faixa e apresenta, versículo por versículo, com a
referência na tela. Depois de baixada, a versão funciona sem internet. O 4clip continua sem saber o
que é um versículo: tudo mora no plugin.

## Decisões

Tomadas sem perguntar, pelo caminho mais conservador e fiel ao mockup:

| # | Decisão | Motivo |
|---|---|---|
| D1 | Plugin **separado** do Meu Hinário: id `br.com.meuhinario.biblia`, nome `Bíblia`, vendor `Meu Hinário`, tipo `bible`, ações `biblia.*` | Pedido do usuário; um plugin não lê dados de outro |
| D2 | Compilado junto com o 4clip (não `.4clipplugin`), registrado em `src/main.cpp` logo depois do Meu Hinário; começa **desligado** | Consultas, parâmetros, `publishState` e prévia do rascunho ainda não atravessam a ponte dos instalados |
| D3 | Só `GET /api/v1/bible/versions` e `GET /api/v1/bible/versions/{id}/package`; livros, capítulos, faixas e busca são locais, no pacote baixado | Funciona sem internet no evento; uma requisição por versão |
| D4 | O pacote é guardado com os bytes exatos e só é aceito se `sha256(corpo) == X-Content-SHA256` (sem o cabeçalho: recusa); ao abrir, o sha256 guardado é conferido de novo | Arquivo mexido ou truncado vira "não baixada", nunca texto errado no ar |
| D5 | "Atualização disponível" = `checksum` da lista diferente do guardado; o pacote vai com `If-None-Match` (304 = em dia; sem ETag no servidor, o sha decide) | Funciona com ou sem o ETag do servidor |
| D6 | Pacote de no máximo 30 MiB | O mesmo limite do cliente desktop do Meu Hinário |
| D7 | Visual **próprio, por input** ("Exibição" do mockup): Tela cheia / Lower third / Sobre a câmera; referência no topo ou no rodapé; dividir versículos longos; um versículo por tela; mostrar a versão | Não usa as configurações de apresentação da conta (dado de outro plugin) |
| D8 | Desenho pelo mesmo `panel.html` do Meu Hinário (em `plugins/common`, sem mudar um byte, licença intocada) com o PNG do `SlideRenderer` por baixo | Reaproveitar sem copiar |
| D9–D10 | "Sobre a câmera" = lower third transparente sem caixa, centrado e com sombra; "No topo" põe a referência como primeira parte do texto | É o que o `panel.html` já desenha |
| D11 | Referência no formato do servidor: `Salmos 23:1–3`, com a versão `… · BPM`, parte de versículo dividido `… · 1/2`; na entrada valem ponto ou dois-pontos, hífen ou meia-risca | Mesmo contrato do Meu Hinário e dos webhooks |
| D12 | Telas: port do `splitBibleText` (55 caracteres × 3 linhas, corte só em espaço, nada perdido) | Os dois lados nunca divergem |
| D13 | Versículo combinado (28–29) nunca é dividido; registro vazio não gera tela e não é borda de faixa (o seletor encaixa) | Regra do servidor, sem erro para o operador |
| D14 | **Uma leitura por preset**, compartilhada pelos inputs Bíblia (telão e câmera andam juntos, cada um com o seu visual); posição guardada como (versículo, parte) | Mesma solução do Hinário para quebras diferentes |
| D15 | A fila "LEITURAS DE HOJE" é a da leitura do preset. No "Adicionar input" as passagens acrescentadas só entram ao adicionar; o formulário não tira nada da fila existente. Sem a nota livre por item do mockup: a segunda linha diz versão e quantidade de versículos | O formulário não pode mudar o que está no ar nem a fila |
| D16 | Busca por palavra local, sem acento nem maiúsculas, até 100 resultados ("Mais de 100…") | Offline; `/bible/search` do servidor é rota web |
| D17 | Faixas entre capítulos (`Jo 3:16-4:2`) não são aceitas | O servidor também não aceita |
| D18 | Sem setas nem bloco de informações na prévia do "Adicionar input" (a coluna é do host); clicar num versículo da faixa escolhe o que a prévia mostra | Limite do host |
| D19 | API só por `PluginAction` (`biblia.*`), `state.bible` e o evento `bible.changed`; sem funções com nome (`BibleNext`…) em `src/api` | O genérico já serve |
| D20 | Licença e atribuição da versão **não aparecem** (pedido do usuário): só nome, sigla, revisão, "parcial" e tamanho | Pedido explícito |
| D21 | Atualizar uma versão baixada, ou remover a versão da leitura, fica desligado enquanto um input Bíblia está no ar **ou no preview** ("Tire a Bíblia do ar e do preview para atualizar a versão."); remover pede confirmação ("Sem internet não dá para baixar de novo.") | Nada muda o texto no ar sem o operador; o `PluginHost::inputsOnAir` não separa o preview, então o texto diz os dois (revisão do lote) |
| D22 | O modelo de preset de igreja não ganha input Bíblia | O plugin começa desligado |
| D23 | Vocabulário: "evento" (a fila do mockup vira "fila do evento"); plurais explícitos ("1 versículo" / "%1 versículos") | Regras do projeto |

Decisões da interface (item `biblia-interface`):

| # | Decisão | Motivo |
|---|---|---|
| I1 | Rodapé da fila, só no formulário: "A fila também aparece na janela Bíblia, para quem estiver operando." (o mockup diz "painel principal e app do celular"); na própria janela não aparece | A fila não aparece no painel principal do 4clip e o app 4clip Remoto (`mobile/`) ainda não tem tela de Bíblia; ela só está no `state.bible.queue` da API |
| I2 | Selo do versículo: "NO PREVIEW" no formulário (como o mockup), "ATUAL" na aba (o versículo da leitura) e "ESCOLHIDO" na janela, onde "Apresentar agora" começa (`ReadingHub::present` respeita o `verse`) | O plugin não sabe se o input está no program; nunca escreve "no ar". Na janela a seleção não é a leitura |
| I3 | Ordenar a fila na janela com ↑/↓ (sem arrastar); "Abrir" abre a leitura mantendo mostrado/oculto | Alvos de 36 px e teclado; arrastar fica para depois |
| I4 | Itens acrescentados no formulário aparecem depois da fila do preset, com "Entra na fila ao adicionar o input" e o botão de tirar; o rótulo vai junto no `queueAdd` (`label`, ignorado pelo plugin) | Mostrar o que vai acontecer sem mudar a fila antes da hora |
| I5 | Capítulo numa lista; "Do vers." e "Até o" em campos de número que aplicam ao sair e voltam ao que o seletor encaixou | O seletor é quem encaixa versículos combinados e vazios |
| I6 | Versão inicial do seletor: a do primeiro versículo já escolhido (se ainda baixada); senão a primeira baixada. Essa regra e a da fila do formulário (sem repetir passagem, sem o versículo da prévia) ficam no `QueueDraft` (C++, `tst_bb_interface`) | Conservador; sem preferência gravada |
| I7 | Sem versão baixada, formulário e janela mostram só "Baixe uma versão da Bíblia para usar sem internet." e a lista de versões | Sem versão, nada mais funciona |
| I8 | "Apresentar agora" e "Pôr na fila" recusados: o motivo vem do hub (`ReadingHub::refusal`): sem input Bíblia, "Adicione um input Bíblia ao preset para apresentar e montar a fila."; passagem sem texto na versão, um aviso para conferir a versão | A leitura mora nos inputs (preset); o QML só mostra |
| I9 | Aba: versão da leitura que não está neste computador mostra "A versão %1 não está neste computador." e "Baixar agora", desligado sem internet (lista de versões é a última gravada) com o motivo. Enquanto isso (e enquanto a versão carrega), ‹ › e "Apresentar" ficam desligados; "Parar" continua | Fiel ao desenho; o download falharia; as ações seriam recusadas sem retorno |
| I10 | Busca por palavra sem resultado: "Nenhum resultado na versão selecionada" | Evita "0 resultados" |
| I11 | A janela Bíblia **não** lembra posição e tamanho (a do Hinário lembra, com `WindowPlacement` do Meu Hinário) | Precisa de C++ próprio no plugin; fica como pendência |

## O que o plugin registra no 4clip

- Tipo de input `bible` ("Bíblia", categoria Plugins, dica "Versículos por referência, em várias
  versões"), com formulário (`qml/BibleForm.qml`), aba (`qml/BibleTab.qml`), prévia do rascunho
  (`draftPreview`), cartão com ‹ anterior, mostrar/ocultar, próximo › e a lupa da janela; setas
  ← / → e `NextItem`/`PreviousItem` da API seguem próximo/anterior; Home e `FirstItem` voltam ao
  início da passagem (`biblia.first`, a `firstAction` do tipo).
- Ações (atalhos, gatilhos e API): `biblia.previous`, `.next`, `.toggle`, `.present`, `.stop`,
  `.first`, `.nextPassage`, `.previousPassage`; `biblia.openWindow` só no computador; só pela API
  (com parâmetros): `.open` e `.queueAdd` (`reference`, `version`), `.queueRemove` (`index`),
  `.queueMove` (`from`, `to`), `.verse` (`value`).
- Página Configurações › Plugins › Bíblia (`qml/BibleSettings.qml`) e a janela Bíblia
  (`qml/BibleWindow.qml`).
- Evento `bible.changed` (webhooks e API) e o `bible` do `state` da API.
- Linha do cartão: "Salmos 23:1 · 1/6", "Salmos 23:1 · oculto", "Nenhuma passagem",
  "Versão %1 não baixada", "Carregando a Bíblia…".

## Experiência do operador

- **Adicionar input › Bíblia** (mockup AddBible): BUSCAR por referência (campo, "Ir", dica
  "Abreviações aceitas…" / "Entendido: …" / erro em vermelho) ou por palavra (contagem e lista;
  clicar leva o seletor ao versículo); Versão (com "Baixar outra versão…", que abre a lista ali
  mesmo), Livro, Capítulo, Do vers., Até o; "SALMOS 23 · 6 VERSÍCULOS" e "Seleção: …"; a lista
  de versículos (faixa realçada, o da prévia com "NO PREVIEW"; clicar fora da faixa a troca);
  EXIBIÇÃO; LEITURAS DE HOJE com "Adicionar Sl 23:1–3". Grava em `settings.state`: `style`,
  `firstPassage` (com `verse`) e `queueAdd`; o plugin aplica uma vez ao criar o input.
- **Aba do input** (dentro da aba Geral do painel de propriedades): passagem atual e "Tela %1 de
  %2", "Abrir Bíblia", "‹ Versículo anterior", "Próximo ›", "▶︎ Apresentar"/"■ Parar", os
  versículos da passagem (`ReadingHub::verses`, um `VerseListModel`: andar na passagem só
  avisa as linhas que mudaram; clique pula e mostra) e a exibição deste input.
- **Janela Bíblia** (não modal, 1120×700, Esc fecha): busca, seletor com os versículos,
  "Pôr na fila" e "Apresentar agora" (troca a passagem dos inputs Bíblia sem cortar, a partir
  do versículo ESCOLHIDO) e a fila
  (abrir, subir, descer, tirar; a leitura atual não sai).
- **Configurações › Plugins › Bíblia:** versões do Meu Hinário (Baixar, Baixando…, Atualizar,
  Remover, erro em vermelho), "Espaço usado", estado da lista e "Atualizar lista".

## Vaga no modelo Culto

O modelo "Culto" (`src/core/templates/ChurchTemplate`) cria o input 10, "Versículo" (lower third,
aba Palavra, no bloco Palavra do roteiro). Com a Bíblia ativa ao criar o preset, ele vira o input
Bíblia do plugin (`br.com.meuhinario.biblia`, tipo `bible`, estado vazio: leitura vazia em lower
third, detalhe "Bíblia · Bíblia"), com o mesmo id, nome, abas e posição (`TemplatePluginSlot`, ver
"Presets: modelos por tipo de evento" em [ARCHITECTURE.md](../ARCHITECTURE.md)). Com o plugin
desligado fica a lower third comum. O plugin continua desligado na primeira vez (ativar baixa o
catálogo de versões).

Sem versão baixada nada quebra: o cartão e a aba mostram "Nenhuma passagem" e "Abra a janela
Bíblia para escolher", e a janela pede para baixar uma versão. `tst_bb_template` confere que o id e
o tipo citados em texto no core são os do plugin.

## Onde fica o código

```
plugins/biblia/
  domain/   biblia_domain: pacote, passagens, referências (parser e formato), telas,
            estilo, leitura e fila, busca local — sem QObject
  library/  biblia_library: BibleClient (HTTP, sha256, 304), BibleStore (disco),
            LoadedVersions (carga fora da interface), VersionDownloads
  app/      biblia_plugin: BibliaPlugin, ReadingHub (+ ReadingBindings, ReadingView,
            ReadingOutput, ReadingMaps), BibleCommands, BibleEvents, BibleState,
            BibleDraftPreview, VersionsPanel, BiblePicker, VerseFinder, QueueDraft e os modelos
  qml/      módulo FourclipBiblia: BibleForm, BibleTab (+ BibleTabMissing), BibleWindow,
            BibleSettings, ReferenceSearch, PassagePicker, VerseList, DisplayOptions,
            ReadingQueue (+ QueueRow), VersionDownloadsCard, ChoiceRow
  tests/    tst_bb_* do app/ e data/bible-mini.json (pacote sintético, texto de mentira)
```

O QML só lê propriedades e chama invocáveis do `controller` (`library`, `versions`, `hub`) e
dos seletores (`BiblePicker`, `VerseFinder`); nenhuma regra de leitura mora nele.

## Testes

- Domínio: `tst_bb_package`, `_passage`, `_reference`, `_format`, `_slides`, `_style`,
  `_reading`, `_versesearch`.
- Biblioteca: `tst_bb_client`, `_store`, `_downloads`, `_loaded` (rede falsa, sem internet).
- App: `tst_bb_hub`, `_commands`, `_events`, `_draft`, `_look`, `_output`, `_models`,
  `tst_bb_interface` (arquivos QML registrados existem no módulo, o `settings.state` do
  formulário é o que o plugin lê, abrir um resultado da busca escolhe só aquele versículo, as
  regras do `QueueDraft`) e `tst_bb_window` (versículo escolhido, motivo da recusa, versículos
  da leitura sem reset, índice velho da fila, remover a versão no ar ou no preview).
- Modelo: `tst_bb_template` (a vaga do Culto cita o id e o tipo do plugin).

## Fica de fora

- Funções com nome na API (`BibleNext`, `BibleOpen`, `BibleSearch`) e busca pela API; tela de
  Bíblia no app do celular (`mobile/` não foi mexido; ele já pode usar `PluginAction` e ler
  `state.bible`).
- Plugin como `.4clipplugin` instalado.
- Configurações de apresentação da conta do Meu Hinário; nota livre por item da fila; faixas
  entre capítulos; setas e informações na prévia do "Adicionar input"; licença e atribuição.
- Busca na internet; sincronização automática das versões (só manual, por "Atualizar lista").
- Arrastar para ordenar a fila e lembrar a posição da janela Bíblia.
- Nenhuma mudança no servidor é necessária (o ETag do pacote da Bíblia é aproveitado quando
  existe).
