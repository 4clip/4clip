# Plugin Placar — desenho e estado

Estado: implementado em 23/11/2026 na branch `lote-placar` (domínio, plugin no ar, aba, janela,
retomada e o modelo "Evento esportivo"). Depende do [sistema de plugins](SISTEMA-DE-PLUGINS.md) e
da biblioteca comum `plugins/common`. Referência visual: `design/mockup/AddScoreboard.dc.html`
(Adicionar input › Placar), `ScoreboardTab.dc.html` (aba do painel) e `ScoreboardControl.dc.html`
(janela Placar).

## Ideia

O placar é um **input comum** que se liga num overlay (como no vMix), com as regras de cada esporte
(períodos, acréscimos, sets, pênaltis), Desfazer e recuperação depois de queda. O operador marca
ponto pelo cartão, pela aba, pela janela Placar, por atalho, gatilho ou pela API. O relógio corre
**dentro da página** da fonte de navegador (como as páginas de placar do OBS), sem mandar nada ao
motor a cada segundo. O Take continua sem saber o que é um gol: tudo mora no plugin.

## Decisões

Tomadas sem perguntar, pelo caminho mais conservador e fiel ao mockup:

| # | Decisão | Motivo |
|---|---|---|
| 1 | Plugin **compilado junto** (`plugins/placar`, id `app.take.placar`), não pacote `.takeplugin` | O que ele usa ainda não atravessa a ponte dos instalados: `Action::remote`, `publishState`, prévia do rascunho e listas no controlador. Só liga em `take_plugin_api` e `plugins/common`: pronto para virar pacote. |
| 2 | **Ativo na primeira vez** (`PluginRegistry::FirstRun::Active`; os outros começam desligados) | Não usa rede, segredo nem conta; sem isso o modelo esportivo quase nunca teria o placar. O operador desliga em Configurações › Plugins, e a escolha guardada vence. |
| 3 | **Um jogo por preset**: todos os inputs Placar mostram o mesmo jogo (`match: "main"`) | Barra no overlay e tela cheia no intervalo sempre com os mesmos números. Duas quadras ao mesmo tempo fica para depois (o estado já tem `match`). |
| 4 | Modelo "Evento esportivo" com **vaga de plugin** | O core não conhece o plugin: declara a vaga como texto e o App preenche se o plugin estiver ativo. Sem overlay ligado; presets antigos não são migrados. |
| 5 | Relógio **sempre volta pausado** ao abrir | Nunca corre sozinho; o operador escolhe continuar ou somar o tempo parado. |
| 6 | Setas → / ← **não mexem** no placar | Um → por engano não pode trocar o período no meio do jogo; período só por botão, atalho próprio ou API. |
| 7 | **Zerar por atalho sem confirmação** | Atalho não tem diálogo; o Desfazer (20 passos) volta tudo. Na aba e na janela, "Zerar jogo…" confirma. |
| 8 | Futebol com relógio **progressivo acumulado** (2º tempo começa em 45:00) e acréscimos "+N" ao lado, sem parar sozinho; futsal e basquete regressivos param em 0:00 | Como na TV. |
| 9 | Nome do plugin **traduzido** ("Placar" / "Scoreboard") | Não é marca, ao contrário de "Meu Hinário". |
| 10 | Cartão com **Casa +1, relógio, Visitante +1 e Abrir** | −1 só na aba, na janela e por atalho (cartão pequeno, menos erro). |
| 11 | Evento no grupo **"Inputs"** dos webhooks | Não é coisa da igreja. |
| 12 | Saída pela biblioteca comum (`PanelServer`, `FrameWriter` de `plugins/common`) | O desenho previa `PageServer`/`FrameFiles` próprios; a biblioteca comum já existia e ganhou prefixo de caminho (`/sb/`), sem código duplicado. |
| 13 | Vaga de plugin leva também o **detalhe** do cartão ("Placar · Placar") | O substituto é um título ("Título"); sem trocar o detalhe, o cartão do input de plugin diria "Título". |

## Modelo do jogo (`domain/`, `placar_domain`)

Só QtCore/QtGui, sem nada do Take; namespace `take::placar`.

- `GameSetup` (o que o formulário escolhe): esporte, minutos de cada período regular (1–90),
  contagem (progressiva/regressiva), melhor de 3 ou 5 (vôlei), quantos períodos (só "Outro", 1–4).
- `SportRules::of(setup)` monta os períodos (`Regular`, `Break`, `Extra`, `Shootout`, `End`), os
  botões de pontos e o que vale no esporte:

| Esporte | Períodos regulares | Relógio | Pontos | Extras (só por "Ir para") |
|---|---|---|---|---|
| Futebol | 1º tempo, Intervalo, 2º tempo (45 min) | progressivo acumulado, acréscimos "+N" | +1 | Prorrogação 1º e 2º tempo (15 min), Pênaltis |
| Futsal | 1º tempo, Intervalo, 2º tempo (20 min) | regressivo, para em 0:00 | +1 | Prorrogação 1º e 2º tempo (5 min), Pênaltis |
| Vôlei | 1º a 5º set (ou 1º a 3º) | sem relógio | +1 no set | — |
| Basquete | 1º e 2º quarto, Intervalo, 3º e 4º quarto (10 min) | regressivo, para em 0:00 | +1, +2, +3 | Prorrogação 1 a 3 (5 min) |
| Outro | 1º a Nº período (20 min) | à escolha | +1 | — |

- `Match`: pontos (nunca negativos; nos pênaltis vão para `shootout`), períodos (trocar pausa o
  relógio, leva ao começo do período novo e zera acréscimos; `nextPeriod` segue só a sequência
  regular até "Fim de jogo"; vôlei fecha o set dando-o a quem tem mais pontos, empate recusa),
  relógio (`MatchClock`, sem tempo próprio: quem chama passa `nowMs`), acréscimos (0–30, só
  progressivo) e zerar (mantém os times). `MatchPeriods` separa a navegação de períodos.
- `MatchHistory`: até 20 fotos para o Desfazer. Iniciar e pausar não gravam; desfazer um ponto não
  mexe no relógio que corre; desfazer período, zerar ou ajuste volta o relógio pausado.
- `MatchMap`: jogo ↔ `QVariantMap` com `version`; valor fora dos limites (preset editado à mão)
  volta ao padrão.
- Desenho: `ClockText` (`m:ss`, "102:13"), `ScoreboardLook` (barra no topo ou tela cheia; canto
  esquerdo, centro ou direito), `ScoreboardView` (textos já traduzidos), `ScoreboardPainter` com
  `BarPainter` (transparente, margens de segurança de 5%) e `FullScreenPainter` (opaco),
  `ScoreboardMessage` (JSON da página) e `TeamColors` (12 cores fixas: as cores dos times são
  dado, não tema, e chegam ao QML pelo `controller.teamColors`).

## No ar

`ScoreboardOutput` decide para cada input, como o `SlideOutput` do Meu Hinário:

1. **Motor com obs-browser:** `resources/scoreboard.html` servida pelo `PanelServer` comum em
   `http://127.0.0.1:<porta>/sb/<token>`, 1920×1080 transparente. O estado vai por WebSocket só
   quando algo muda; a mensagem leva `clockMs` e `running`, e a página ancora o relógio em
   `performance.now()` e troca o texto uma vez por segundo (sem animação contínua: o CEF só
   repinta quando muda). Regressivo para em 0:00 na página e no hub (`settle`).
2. **Sempre**, o quadro PNG (`FrameWriter` + `ScoreboardPainter`) a cada mudança: é a imagem do
   motor simulado, de um motor sem obs-browser e a que fica se o plugin for desligado. Sem
   página e com o relógio correndo, um PNG novo por segundo (`ClockTicker`, 250 ms, só avisa a
   virada do segundo), com compressão baixa.

## Controles

- **Cartão:** linha de estado `"SED 2 × 1 VNV · 2º tempo"` (com "· relógio parado" quando cabe;
  vôlei `"SED 1 (18) × (21) 2 VNV · 3º set"`), só quando o jogo muda. Botões Casa +1 (`plus`),
  relógio (`toggle`), Visitante +1 (`plus`) e Abrir (`open`).
- **Aba "Placar"** (`ScoreboardTab.qml`): aviso de retomada, pontos, relógio (Iniciar/Pausar,
  ±1 s, ±1 min, "Ajustar para", acréscimos), período (‹ ›, "Ir para", Desfazer, Zerar jogo…),
  times (nome, sigla até 4 letras, cor), esporte e tempo (trocar com o jogo começado pede
  confirmação: zera o jogo), visual deste input e "Abrir janela Placar".
- **Janela Placar** (`ScoreboardWindow.qml`, 1120×700, mínimo 860×520, não modal): dois painéis
  grandes de time, relógio e período no centro, rodapé com Desfazer, Zerar jogo, "No ar agora"
  (`OnAirWatch`, uma vez por segundo só com a janela aberta) e a dica dos atalhos. Esc fecha.
- **Ações** (`app/PlacarActions.h`, rótulo "Placar › %1", todas `remote` menos `openWindow`):
  `placar.homePlus`, `.awayPlus`, `.homeMinus`, `.awayMinus`, `.homePlus2`, `.homePlus3`,
  `.awayPlus2`, `.awayPlus3`, `.clockToggle`, `.clockStart`, `.clockPause`, `.nextPeriod`,
  `.previousPeriod`, `.addedPlus`, `.addedMinus`, `.undo`, `.reset`, `.openWindow`; só pela API,
  com parâmetros: `.setScore` (`team`, `value`), `.setClock` (`value` "32:10" ou segundos),
  `.setPeriod` (`value`, 1 = primeiro) e `.setAdded` (`value`). Ver [API.md](../API.md).
- **API:** `state.scoreboard` (`publishState`, nunca por segundo) e o evento `scoreboard.changed`
  (pontos, período, times, zerar, desfazer; nunca no tique nem ao abrir o preset).
- Sem página em Configurações nesta etapa.

## Estado no preset e retomada

Cada input guarda (`setInputState`, `InputBinding`) `{version, match, layout, corner, game}`. O
`game` é repetido em todos os inputs Placar (apagar um não perde o jogo); ao abrir, vale o de maior
`revision`. O formulário põe `setup` e os times no primeiro input; com jogo existente ele mostra
"Este input vai mostrar o mesmo jogo: %1 × %2" e só o visual.

O preset só vai ao arquivo ao salvar (o automático é a cada 5 min), então o `RecoveryStore` grava
`recovery.json` na pasta do plugin a cada mudança (até 10 jogos). Ao abrir o preset, o
`ResumeNotice` oferece "Usar o mais novo" quando o arquivo local tem revisão maior, e, se o
relógio corria (gravação com menos de 3 h), "Continuar de %1" ou "Somar o tempo parado (+%1)".

## Modelo "Evento esportivo"

O core declara a vaga e não sabe do plugin:

- `src/core/TemplatePluginSlot` (`TemplatePluginSlot` + `TemplatePluginSlots::apply`): o
  substituto (input do modelo) vira o input do plugin quando `isActive(plugin)`, mantendo id, nome,
  abas e posição na grade; plugin inativo, função vazia ou substituto que não existe: nada muda.
- `ProjectTemplates::pluginSlots(key)` → `SportsTemplate::pluginSlots()`: input 4, plugin
  `app.take.placar`, tipo `scoreboard`, estado vazio (o plugin cria o jogo com os padrões:
  futebol, "Casa" × "Visitante").
- `PresetsController::Hooks::pluginActive` (vazio = nenhum plugin) é usado no `newFromTemplate`;
  o `AppController` liga ao `PluginRegistry::isActive`. O substituto continua o título "Placar"
  ("CASA 0 × 0 VISITANTE") para quem desligou o plugin.

## Onde fica o código

```
plugins/placar/
  domain/        placar_domain e os testes tst_sb_rules, _clock, _match, _volley, _history, _map,
                 _clocktext, _painter, _message
  app/           PlacarPlugin (manifesto, tipo, ações, janela), MatchHub (jogo do preset, vínculos,
                 commit), MatchEditor (operações + Desfazer), MatchCommands (ação → operação),
                 InputBinding, ScoreboardOutput, ScoreboardState, ScoreboardEvents, ClockTicker,
                 ClockSource, RecoveryStore, ResumeNotice, OnAirWatch, ScoreboardDraftPreview,
                 ScoreboardController (o `controller` do QML), ControllerMaps, PlacarTexts, PeriodTexts
  qml/           módulo TakePlacar: ScoreboardForm, ScoreboardTab, ScoreboardWindow e as peças
  resources/     scoreboard.html (HTML, CSS e JS no mesmo arquivo, sem rede)
  tests/         tst_sb_plugin, _hub, _commands, _output, _pageserver, _events, _recovery, _draft
```

Contexto de tradução de todo o plugin: `"Placar"`. Registrado em `src/main.cpp` com
`FirstRun::Active`.

## Testes

Domínio e plugin: os `tst_sb_*` acima. No Take: `tst_templatepluginslots` (vaga com plugin ativo
troca o input 4 mantendo id, nome e abas; inativo não muda nada; salvo e reaberto continua igual),
`tst_projecttemplates` (as vagas apontam para inputs que existem), `tst_presetscontroller`
(`newFromTemplate("sports")` com e sem o Placar ativo) e `tst_pluginregistry` (`FirstRun::Active`).

## Fica de fora

- Logotipo dos times (precisa de arquivo no estado do plugin e do `MissingMedia`).
- Cadastro de times do campeonato e tabela/chaves.
- Faltas acumuladas, tempo técnico, posse de bola, cartões, artilheiros, substituições, décimos de
  segundo no basquete, cronômetro de 24 s.
- Animação de gol e som (o operador usa um input de vídeo e um gatilho).
- Tela de placar no app Take Remoto e funções `Score*` dedicadas na API.
- Dois jogos simultâneos no mesmo preset.
- Plugin instalável pela loja (categoria "Placar e esporte").
- Trocar automaticamente o título "Placar" dos presets antigos.
