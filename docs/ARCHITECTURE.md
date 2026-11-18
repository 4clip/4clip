# Arquitetura do Take

## Camadas

```
QML (qml/)                         apresentação, fiel a design/mockup
   │  lê propriedades e chama Q_INVOKABLE de App.<área>
AppController (src/app/)           raiz de composição (singleton `App`): cria, liga, abre projetos
   ├─ InputsController             adicionar, editar, duplicar, remover inputs (rascunho → InputDraft)
   ├─ SwitcherController           preview, program, transições, T-bar, FTB
   ├─ OverlayController            overlays 1–4
   ├─ OutputController             gravação, transmissão, tela cheia no telão
   ├─ StreamingController          destinos de transmissão (chaves no SecretStore)
   ├─ RecordingController          formato, pasta, nome e divisão da gravação
   ├─ PresetsController            salvar, abrir, recentes, modelos (.take)
   ├─ GroupsController             abas de inputs (criar, renomear, cor, ordem, membros)
   ├─ OutputHealth                 saúde ao vivo: taxa, quadros perdidos, nível, relógio
   ├─ ProgramLoudness              LUFS do program (EBU R128) e faixa para o operador
   ├─ MediaController              tocar/pausar, ir a um ponto, item anterior/próximo
   ├─ RundownController            Programação: itens, blocos, horário, seleção e avanço
   │    (RundownEditor, RundownModel, RundownSelection, RundownPlayback)
   ├─ PerformanceStats             FPS, render, CPU, GPU
   └─ modelos                      InputModel (+ InputFilterModel), GroupModel, AudioModel
        │  comandos (setProgramSource, startTransition...) / sinais (progresso, stats, níveis)
Engine (src/engine/Engine.h)       interface abstrata do motor de vídeo e áudio
   ├─ SimulatedEngine              timers e placeholders, sem vídeo real
   ├─ FakeEngine (tests/)          registra comandos para os testes
   └─ ObsEngine (src/obs/)         libobs: runtime, fábrica de fontes, cenas por input,
                                   barramento de saída, displays, gravação

VideoSurface (src/display/)        janela nativa sobre um item QML onde o motor desenha a 30 fps
                                   (monitores, telão); recebe App.displays
ThumbnailView (src/display/)       quadro pequeno desenhado pelo próprio QML, ~10 fps (grade,
                                   multiview, reserva sem janela nativa); recebe App.thumbnails

core/ (src/core/)                  domínio puro usado por todos: Project, Input, InputKind, Group,
                                   InputCatalog (tipos disponíveis), InputDraft (formulário ↔ Input)
```

Regras principais:

- **O QML nunca fala com o motor** e nunca decide estado. As regras ficam nos controladores, que têm testes com o `FakeEngine`.
- **O motor só executa e informa.** Trocar o simulado pela libobs não muda comportamento nem interface.
- **Projeto entra por um lugar só:** `AppController::openProject(const Project&)`, chamado pelo `PresetsController` (arquivo `.take` lido pelo `ProjectSerializer`, ou um modelo de `ProjectTemplates`). O caminho inverso é `AppController::currentProject()`, que monta o Project a partir dos modelos e do switcher para salvar.
- **Ids estáveis** (`InputId`) em todo lugar; o número mostrado na grade é só a posição.

## Motor: sinais e threads

Comandos são chamados na thread do Qt. Os sinais do `ObsEngine` sempre chegam na thread do
Qt: o que vem de threads da libobs (fim de transição, estado das saídas, loudness) passa por
`QMetaObject::invokeMethod(..., Qt::QueuedConnection)`.

| Sinal                     | Frequência                 | Origem na libobs                                   |
|---------------------------|----------------------------|----------------------------------------------------|
| `statsUpdated`            | 1×/s                       | fps, tempo de render, CPU                          |
| `outputStatsUpdated`      | 1×/s                       | bytes, quadros perdidos e destinos travados (`ObsStreamer`) |
| `mediaStatusChanged`      | 4×/s (timer de 250 ms)     | posição/duração/estado da mídia atual (`ObsMediaMonitor`); "sem mídia" quando ela some |
| `programLoudness`         | ~5×/s                      | áudio cru da mixagem 0 medido pelo `LoudnessMeter` (`ObsLoudness`) |
| `sequencePositionChanged` | a cada troca de item       | `ObsSequencePlayer`                                |

Só o que está no ar toca: a libobs recomeça o vídeo ao entrar no ar, então os controles de
mídia sob o preview só mostram tempo (os slides trocam de página no preview normalmente).

## Programação

A `Rundown` fica no `Project` (preset): itens que apontam para inputs, blocos de itens
consecutivos com nome e "avançar sozinho", hora de início. As regras de edição (agrupar,
desagrupar, mover, soltar sobre outro item) estão em `RundownEditor` (domínio, testado);
`RundownPlayback` segue o program e o preview do switcher para marcar NO AR / PREVIEW e
manda o próximo item ao ar quando a mídia do atual termina. Itens de inputs apagados saem
sozinhos; abrir outro preset zera as marcas.

## Atalhos de teclado

Uso para o operador: [ATALHOS.md](ATALHOS.md).

- `Shortcut` (core): teclas em texto portável do `QKeySequence` ("Ctrl+1", "Space") → função,
  número (posição na grade ou canal), input e transição. Os padrões estão em `Shortcut::defaults()`.
- `ShortcutKeyFilter` (app): filtro de eventos instalado na aplicação no `main.cpp`. Vê a tecla
  na janela, ignora repetição, modificador sozinho e o Shift de símbolos ("?"), e deixa passar o
  que é do foco (campo de texto, botão ou T-bar com foco de teclado).
- `ShortcutController` (`App.shortcuts`): gerais no `QSettings`, do preset em `Project.shortcuts`
  (o do preset vale primeiro), gravação de teclas, conflitos e a lista para o QML. Fica suspenso
  enquanto `ModalState.active`.
- `ShortcutRunner`: executa a função pelos controladores do switcher. Parar gravação ou
  transmissão emite `stopConfirmationRequested` e a tela principal mostra a confirmação.
- Dica nos botões: `TButton.shortcutAction` mostra o atalho no tooltip e na acessibilidade.

## Painel de propriedades

As abas Imagem, Posição, Áudio e Camadas ficam no `Input` (`ImageAdjust`, `Placement`,
`InputAudio`, `InputLayer`) e chegam ao motor por comandos próprios (`setInputImage`,
`setInputPlacement`, `setInputAudio`, `setInputLayers`): mudar uma aba não recria a fonte, então
uma câmera no ar não pisca. Só configuração da fonte e texto passam por `updateInput`.
Gatilhos (`Trigger`) não vão ao motor: o `TriggerController` observa o program e age pelos
controladores de overlay e de saídas. Ao remover um input, `InputsController` tira dos outros
as camadas e os gatilhos que o usavam.

## Como o modelo do vMix vira libobs (etapa 2)

| Take / vMix            | libobs                                                        |
|------------------------|---------------------------------------------------------------|
| Input                  | duas `obs_scene` privadas: a externa (vai ao ar) tem o item do conteúdo e as camadas; a de conteúdo tem as fontes do próprio input |
| Aba Imagem             | filtros `color_filter_v2` / `chroma_key_filter_v2` na cena de conteúdo (`ObsImageFilters`) |
| Aba Posição            | transformação e recorte do item do conteúdo (`ObsPlacement`)  |
| Aba Áudio              | volume, sync offset e filtros de áudio nas fontes do input (`ObsAudioFilters`) |
| Aba Camadas            | cenas de outros inputs como itens da cena externa (`ObsLayerStack`) |
| Preview / Program      | duas cenas ativas; o program vai para o canal de saída 0      |
| Transição (Fade, Wipe…) | `obs_source` de transição (`fade_transition`, `wipe_transition`…) |
| T-bar                  | `obs_transition_set_manual_time`                              |
| Overlay 1–4            | canais de saída 1–4 (`obs_set_output_source`) por cima do program |
| FTB                    | transição para uma cena preta                                 |
| Gravar / Transmitir    | `obs_output` (ffmpeg_muxer / rtmp_output) + encoders; um rtmp_output com encoders próprios por destino |
| Chave de transmissão   | Keychain do macOS (`KeychainSecretStore`), pelo id do destino |
| Tela cheia (telão)     | janela Qt no monitor escolhido renderizando o canal de saída  |
| Preview no app         | `obs_display` desenhando dentro de um item QML (janela nativa) |

## Roteiro

1. **Interface** (feito): janela principal, motor simulado, saída em tela cheia.
2. **Motor libobs** (feito, falta conferir com dispositivos): `ObsEngine`, cenas por input, transições reais (Fade, Wipe; Merge e Stinger como fade até existirem as configurações delas), overlays nos canais 1–4, FTB com fade, preview e program em janelas nativas, miniaturas reais na grade (render fora da tela), gravação em MP4 fragmentado, câmera padrão do sistema, microfone padrão no mixer com medidor, volume, mudo e Master. Falta conferir na tela: imagem da câmera, áudio do microfone e um arquivo gravado.
3. **Adicionar input e propriedades** (em andamento): feito: diálogo "Adicionar input" (casca A), formulários de Câmera, Captura de tela, Imagem, Vídeo/áudio, Lista/Playlist, Slides PDF e Título (texto), painel de propriedades ao vivo (nome, abas, configurações, duplicar, remover). Lista e Slides usam uma sequência de mídia (SequenceCursor + ObsSequencePlayer; páginas do PDF por SlideDeck com cache), com posição e setas ‹ › no cartão. Falta: NDI/SRT, Navegador (precisa da libobs compilada por nós), PowerPoint direto (hoje: exportar PDF), prévia ao vivo no diálogo. Painel de propriedades com as abas Imagem (cor, chroma key), Posição (zoom, pan, rotação, recorte, posições prontas), Áudio (ganho, atraso, noise gate, compressor; buses, equalizador e solo na etapa 4), Camadas (até 10 inputs por cima, sem ciclos) e Gatilhos (overlay e gravação ao entrar/sair do ar; webhook na etapa 5).
4. **Configurações e transmissão** (em andamento): feito: presets `.take` (JSON versionado por `ProjectSerializer`, tipos de input pelo nome), tela de presets (novo, modelos, abrir arquivo, recentes, abrir ao iniciar, arquivos faltando), "Salvar preset" e Cmd+S, salvamento automático a cada 5 min. Configurações (casca B) com Geral (idioma) e Transmissão: até 3 destinos RTMP/RTMPS ao mesmo tempo (YouTube, Facebook, personalizado), cada um com qualidade, encoder e áudio próprios (`ObsStreamer`, uma saída e encoders por destino), reconexão automática e gravar junto. As chaves ficam no Keychain (`SecretStore`), nunca no preset. Gravação: qualidade (H.264 alta/econômica, HEVC, ProRes 422 Proxy), MP4/MOV, pasta, nome com {preset}/{data}/{hora}, divisão por tamanho ou tempo (partes nomeadas pela libobs), espaço em disco e gravações recentes (`RecordingController` monta o `RecordingTarget`; `ObsRecorder` escolhe o encoder pelo codec, de preferência VideoToolbox). Falta: MultiCorder (ISO) e replay, login na conta do YouTube (evento agendado), saídas e multiview, configurações gerais, "Localizar…" para arquivos movidos e empacotar mídias.
5. **API**: WebSocket (porta 4600), HTTP (4601), webhooks, pareamento do app mobile.
6. **Plugins**: sistema de plugins do Take. O primeiro é o do Meu Hinário, que conecta ao app e apresenta no Take o que o operador escolher (hinos, letras, leituras). Hinário e Bíblia não são tipos de input do Take; vêm por plugin.

## Licença

A libobs é GPL v2. Como o Take vai linkar a libobs, o aplicativo desktop também será GPL v2. Apps separados que só conversam pela rede (app mobile, painéis) podem ter licença própria.
