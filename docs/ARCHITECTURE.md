# Arquitetura do Take

## Camadas

```
QML (qml/)                         apresentação, fiel a design/mockup
   │  lê propriedades e chama Q_INVOKABLE de App.<área>
AppController (src/app/)           raiz de composição (singleton `App`): cria, liga, abre projetos
   ├─ InputsController             adicionar, editar, duplicar, remover inputs (rascunho → InputDraft)
   ├─ DraftPreviewController       prévia ao vivo do "Adicionar input": debounce, um rascunho
   │    (DraftPreview)             por vez, validação, limpeza ao fechar
   ├─ SwitcherController           preview, program, transições, T-bar, FTB
   ├─ OverlayController            overlays 1–4
   ├─ OutputController             gravação, transmissão, tela cheia no telão
   ├─ ExternalOutputController     saídas externas 1–4: fonte, destino (monitor, janela, NDI,
   │    (OutputRouting,            SDI, câmera virtual), ligada; regras de monitor
   │     EngineOutputSync,
   │     ExternalOutputModel)
   ├─ MultiviewController          layout, quadros, relógio, tally e nomes (MultiviewModel)
   ├─ StreamingController          destinos de transmissão (chaves no SecretStore; endereço
   │                               público opcional por destino, o `watch_url` de stream.started)
   ├─ RecordingController          formato, pasta, nome e divisão da gravação (e as opções
   │                               do MultiCorder e do replay, que ficam no mesmo RecordingSettings)
   ├─ MultiCorderController        MultiCorder (ISO): inputs marcados, ligar/desligar, junto com REC
   ├─ ReplayController             replay: liga/desliga com a opção do preset, salvar (F9, API)
   ├─ AudioSettingsController      Configurações › Áudio: monitoramento, sincronia, mono, referência
   ├─ VideoSettingsController      Configurações › Vídeo: formato e processamento do preset (travado no ar)
   ├─ AppPreferencesController     Configurações › Geral: pasta de mídia, confirmar ao fechar,
   │    (MediaFolder, OnAirWatch,  impedir repouso (preferências deste computador, QSettings)
   │     SleepInhibitor)
   ├─ MidiController               controladores MIDI: pads → atalhos, aparelhos detectados
   │    (MidiInput, MidiPressDetector)
   ├─ PresetsController            salvar, abrir, recentes, modelos (.take)
   ├─ PresetLinkController         links take://open?preset=<nome>: qual preset abrir (OpenLink)
   ├─ MissingMediaController       "Localizar…" de arquivos movidos (preset fechado ou aberto)
   │    (OnAirSourceUpdates)       recria a fonte de input no ar só quando ele sai do ar
   ├─ MediaPackController          empacotar mídias ao salvar (MediaPackJob, cópia em thread)
   ├─ GroupsController             abas de inputs (criar, renomear, cor, ordem, membros)
   ├─ OutputHealth                 saúde ao vivo: taxa, quadros perdidos, nível, relógio
   ├─ ProgramLoudness              LUFS do program (EBU R128) e faixa para o operador
   ├─ MediaController              tocar/pausar, ir a um ponto, item anterior/próximo
   ├─ RundownController            Programação: itens, blocos, horário, seleção e avanço
   │    (RundownEditor, RundownModel, RundownSelection, RundownPlayback)
   ├─ PerformanceStats             FPS, render, CPU, GPU
   ├─ PerformanceTestController    teste de desempenho: formatos, andamento, recusa no ar, último
   │    (PerformanceTestStore,     resultado deste computador (QSettings)
   │     PerformanceResultModel)
   ├─ ComputerImpact               impacto no computador: GPU/CPU estimadas pelo último teste
   ├─ ApiController (src/api/)     API na rede local: WebSocket e HTTP, token, clientes
   │    (ApiFunctions, ApiState, ApiProtocol, WebSocketApiServer, HttpApiServer, ApiClientModel,
   │     ApiTokenRegistry, ApiPairing: permissões por token e pareamento do app mobile)
   ├─ WebhookController            webhooks: cadastro, eventos, fila, tentativas, histórico
   │    (src/webhooks/; WebhookEventSource, WebhookDispatcher, WebhookModel, WebhookDeliveryModel)
   └─ modelos                      InputModel (+ InputFilterModel), GroupModel, AudioModel
        │  comandos (setProgramSource, startTransition...) / sinais (progresso, stats, níveis)
Engine (src/engine/Engine.h)       interface abstrata do motor de vídeo e áudio
   ├─ SimulatedEngine              timers e placeholders, sem vídeo real
   ├─ FakeEngine (tests/)          registra comandos para os testes
   └─ ObsEngine (src/obs/)         libobs: runtime, fábrica de fontes, cenas por input,
                                   barramento de saída, displays, gravação, MultiCorder
                                   (ObsIsoRecorder) e replay (ObsReplayBuffer)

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

## Saídas externas e multiview

`OutputSettings` fica no preset (`outputs` no `.take`): as quatro saídas (fonte, destino,
ligada) e o multiview (layout, quadros por layout, relógio, tally, nomes, medidores).

- `OutputRouting` (core) decide onde cada saída ligada vai parar: um monitor recebe uma tela
  cheia só (a saída de número menor fica com ele; a outra mostra "Monitor já usado"), monitor
  escolhido e desligado não abre nada ("Monitor desconectado") e volta sozinho ao ser ligado,
  "segundo monitor (automático)" pega o primeiro monitor livre que não é o do Take e, sem
  ele, abre numa janela. Monitores escolhidos pelo nome têm prioridade sobre o automático.
- `ScreenList` (display) é a porta para os monitores: `QtScreenList` no app (id estável =
  nome + número de série), uma lista fixa nos testes. O monitor "do Take" (`ScreenInfo::primary`)
  é o da janela principal, não o principal do sistema, para o automático nunca cobrir o operador.
- Monitores e janelas são do Take: `OutputWindow.qml` (uma por saída, via `Instantiator` no
  `Main.qml`) abre onde `App.externalOutputs.outputs` manda, com `VideoSurface` para program,
  preview, input ou os quadros do multiview (`MultiviewGrid`). Esc ou fechar desliga a saída.
- NDI, placa SDI/HDMI e câmera virtual são do motor: `Engine::supportsEngineOutput`,
  `startEngineOutput(slot, EngineOutputRequest)`, `stopEngineOutput(slot)` e o sinal
  `engineOutputStateChanged`. O `EngineOutputSync` só manda o que mudou e guarda o estado
  confirmado (iniciando, no ar, falhou). O multiview não vai ao motor (é composto pelo QML), e
  "Tela preta" (ou input apagado) também não: a saída do motor para, nunca manda o program.
  O `SimulatedEngine` simula NDI e câmera virtual; o `ObsEngine` ainda não tem nenhum dos três
  (etapa 4: plugins DistroAV e DeckLink, extensão de câmera virtual do macOS) e a tela mostra
  esses destinos como indisponíveis.
- O botão Tela cheia do rodapé (`App.output.fullscreenOutput`) e a primeira saída que leva o
  program a um monitor ou janela são o mesmo interruptor (ligados no `AppController`; regra em
  `ProgramScreenOutput`). Ele nunca liga NDI, SDI ou câmera virtual: sem saída assim, ajusta
  uma saída desligada para program no segundo monitor automático (ou não faz nada, com as
  quatro em uso). O selo NO TELÃO e a legenda do botão seguem o que está de fato na tela
  (`screenOutputShowing`, `screenOutputStatus`), não só o pedido.
- Input apagado ou que o preset cita e não abriu: a saída e o quadro do multiview que o
  mostravam ficam pretos de vez (o `InputModel` reaproveita ids).
- Medidores de áudio por quadro do multiview: desligados até o motor medir cada input (etapa 4).

## Programação

A `Rundown` fica no `Project` (preset): itens que apontam para inputs, blocos de itens
consecutivos com nome e "avançar sozinho", hora de início. As regras de edição (agrupar,
desagrupar, mover, soltar sobre outro item) estão em `RundownEditor` (domínio, testado);
`RundownPlayback` segue o program e o preview do switcher para marcar NO AR / PREVIEW e
manda o próximo item ao ar quando a mídia do atual termina. Itens de inputs apagados saem
sozinhos; abrir outro preset zera as marcas.

## Configurações gerais (deste computador)

Configurações › Geral guarda no QSettings do computador o que não é do projeto:

- Idioma: `LanguageController` (só os idiomas que têm tradução embutida).
- Tema: só Escuro existe; Claro e Do sistema aparecem desligados (etapa 4).
- Pasta padrão de mídia: `AppPreferencesController` + `MediaFolder` (padrão: Filmes do usuário,
  ou Documentos). A escolhida que sumiu (disco externo) ou ficou sem permissão cai na do sistema
  e a página avisa; espaço livre por `QStorageInfo`. Os seletores de imagem, vídeo, lista e
  slides abrem por `startFolderFor(arquivo)`, conferido a cada abertura: a pasta de mídia com o
  campo vazio, senão a do arquivo.
- Abrir último preset ao iniciar: a mesma marca `presets/autoOpen` do "Abrir ao iniciar" da tela
  de presets (`PresetsController::startupPreset`/`setOpenLastAtStartup`), sem opção duplicada.
  Marca num arquivo que sumiu não conta como ligada e a página avisa (`missingName`).
- Confirmar antes de fechar: um só `OnAirWatch` (gravação, transmissão, telão ou saída externa
  ligada), criado pelo App e passado ao `AppPreferencesController` e ao `VideoSettingsController`
  (que trava o formato). A propriedade `closeNeedsConfirmation` muda ao vivo; o `onClosing` da
  janela principal (botão fechar e Cmd+Q) só pergunta (`ConfirmDialog`) e chama `allowClose()`,
  e a pergunta aberta fecha sozinha se nada mais está no ar.
- Impedir repouso: `SleepInhibitor` (src/platform). No macOS, `MacSleepInhibitor` cria uma
  asserção `kIOPMAssertionTypePreventUserIdleDisplaySleep` ("Take aberto: evita o repouso") enquanto o Take estiver
  aberto e a opção ligada; a de tela porque o operador e o telão precisam da imagem (ela também
  impede o repouso do sistema). Nas outras plataformas, `NullSleepInhibitor`.
- Verificar atualizações: desligado até existir servidor de atualização.

## Configurações de áudio e vídeo

`AudioSettings` fica no preset (`audioSettings` no `.take`) e chega ao motor por
`loadProject` e `Engine::setAudioSettings`: na libobs, o `ObsAudioMixer` aplica saída de
monitoramento, atraso (sync offset) e mono forçado às fontes dos canais do mixer. O nível de
referência só muda os medidores do mixer. Buses A–G, roteamento, limiter, fones e taxa de
amostragem aparecem desligados (etapa 4).

O formato de vídeo (`VideoFormat`) muda sem reabrir o projeto: `VideoSettingsController`
pede `Engine::setVideoFormat(formato, inputs)` e só adota o formato quando o motor confirma
por `Engine::videoFormatChanged` (que traz o formato anterior quando a placa recusa; o mesmo
sinal corrige o controlador quando `loadProject` recusa o formato de um preset). Na libobs,
`ObsEngine` faz `obs_reset_video` (e volta ao formato anterior se o novo falhar), ajusta o
preto do FTB (`ObsProgramBus::setFormat`) e refaz as fontes de cada input dentro das mesmas
cenas, então program, preview, overlays e displays seguem no ar; mídias recomeçam. A troca fica
travada (`locked`, pelo `OnAirWatch`) com gravação, transmissão, telão ou saída externa ligada.

O processamento (`VideoProcessing`, `videoProcessing` no `.take`; preset antigo sem ele usa os
padrões) segue o mesmo caminho: `Engine::setVideoProcessing(processing, inputs)` e confirmação
por `videoProcessingChanged`. Na libobs, a qualidade de redimensionamento (bicúbico, bilinear,
Lanczos) é o filtro dos itens das cenas (`obs_sceneitem_set_scale_filter`, por `ObsScaleFilter`
em todos os itens de `ObsInputScenes`), onde a imagem é de fato redimensionada: a fonte
enquadrada no canvas e o zoom da aba Posição. O `scale_type` do `obs_video_info` não serve: só
vale com saída de tamanho diferente da base, e o Take usa as duas iguais. Trocar o filtro não
refaz vídeo nem fontes. A decodificação por hardware é o `hw_decode` das `ffmpeg_source` de vídeo
e de lista (`ObsSourceFactory`, `ObsSequencePlayer`), lido só ao criar a fonte: trocar refaz só
os inputs de Vídeo e Lista (`VideoProcessing::needsNewSource`), que recomeçam. Com uma saída da
libobs ativa (`obs_video_active`), o motor recusa a troca como recusa a de formato. A escala da
transmissão para outra resolução (`obs_encoder_set_scaled_size`) ainda não segue a escolha. `Engine::gpuName()`
mostra a placa (no `ObsEngine`, `gs_get_renderer` do contexto gráfico; no simulado, "Simulado");
escolher a GPU e baixa latência aparecem desligados
(etapa 4). Displays de um
input (`ObsDisplays`) são reapontados para a cena atual sempre que as cenas são refeitas
(`loadProject`, input adicionado ou removido).

## Teste de desempenho e impacto no computador

Configurações › Vídeo, cartões TESTE DE DESEMPENHO e IMPACTO NO COMPUTADOR.

- `PerformanceTestController` (`App.performanceTest`) pede ao motor
  `Engine::startPerformanceTest({720p30, 1080p30, 1080p60, 4K30}, 7 s cada, encoder da gravação)`
  e segue `performanceTestProgress` (formato, fração, segundos restantes), `performanceTestMeasured`
  (um `FormatMeasurement` por formato) e `performanceTestFinished`. Só começa com nada no ar
  (`OnAirWatch`: gravação, transmissão, MultiCorder, telão, saídas externas) e com o replay
  desligado (`blocker`: "onAir" ou "replay"); se algo entra no ar no meio, cancela. Só um teste
  inteiro vira resultado: cancelado, falho ou incompleto não apaga o anterior. O último resultado
  fica no QSettings deste computador (`PerformanceTestStore`: `performanceTest/testedAt` e
  `performanceTest/samples`), não no preset.
- Veredito por formato (`PerformanceRating`, core): carga = custo do quadro / tempo do quadro
  (1000 / fps). < 35 % "Com muita folga", < 60 % "Com folga", < 85 % "Aguenta, sem sobra", senão
  "Não recomendado". Quadros perdidos na medida pioram: > 0,5 % no máximo "Aguenta, sem sobra",
  > 2 % "Não recomendado"; 1 ou 2 quadros isolados não contam.
- `FormatMeasurement` separa o que é GPU do resto: `gpuMs` (só o tempo de GPU da cena),
  `frameCostMs` (o gargalo: o maior entre a GPU e o acréscimo no tique da thread de vídeo, que vai
  para o veredito), `measuredFps` (a cadência em que rodou, a do program) e `encoded` (o encoder
  ficou ligado). Formato com taxa acima da do program (1080p60 com o program em 30) é
  `isExtrapolated()`: o custo por quadro é medido, mas nada saiu a 60; o cartão escreve
  "Estimado". Sem encoder, o cartão escreve "Sem medir a codificação".
- `ComputerImpact` (`App.computerImpact`) usa `ImpactEstimate` (core): a amostra da mesma altura e
  taxa mais próxima do formato do projeto; sem a mesma altura (1440p, 576p, vertical), a de número
  de pixels mais próximo, com o custo na proporção dos pixels. GPU = tempo de GPU da amostra
  (`gpuMs`; `frameCostMs` em resultados antigos) × escala de pixels × fps do projeto; CPU = CPU da
  amostra × escala × fps do projeto / fps da amostra — é a CPU que o teste acrescentou ao Take
  aberto, por isso o cartão diz "CPU extra estimada"; as duas × (1 + 0,03 por input além dos 6 da
  cena de teste + 0,05 por câmera + 0,15 por destino de transmissão + 0,35 por ISO), limitadas a
  100 %. Nível pela GPU: ≥ 70 % no limite (vermelho), ≥ 40 % moderado (amarelo). Sem teste, GPU e
  CPU ficam "—". Inputs, câmeras do projeto ("Câmeras no projeto": o modelo não sabe se o aparelho
  está aberto), destinos, ISOs e o disco por hora (`RecordingController`, program + ISOs) são os do
  projeto.
- Enquanto o teste roda, `SystemWebhookEvents` não gera `performance.warning` (a carga é de
  propósito; `PerformanceAlarm::ignore` rebaseia os quadros atrasados).
- `SimulatedEngine`: `SimulatedPerformanceTest`, números fixos (720p 5,5 ms, 1080p 12,5 ms, 4K
  32 ms por quadro), 0,4 s por formato.
- libobs (`ObsPerformanceTest`, ligado no `ObsEngine`): 1 s de base (tempo médio do tique da
  thread de vídeo e CPU do processo sem o teste); depois, por formato, uma `ObsBenchScene`: canvas
  privado (`obs_canvas_create_private`, um mix a mais no laço de render com o tamanho do formato e
  a cadência do program; o program não muda) com duas cenas carregadas (imagem cobrindo o quadro,
  três caixas semitransparentes, duas imagens menores, tudo em movimento) e um `fade_transition`
  reiniciado a cada segundo; o encoder da gravação (`ObsEncoders::createVideo`) no vídeo do canvas
  (com um AAC só do teste, sem tocar nos encoders do program) e uma `ffmpeg_muxer` gravando um .mov
  (aceita H.264, HEVC e ProRes) num `QTemporaryDir` apagado no fim (sem saída ativa a libobs não
  liga o encoder). Se a saída não fica ativa até o fim da medida (`obs_output_active`), a medida sai
  com `encoded = false`. 30 % do tempo para estabilizar e o resto medindo (`ObsBenchMeter`): tempo
  de GPU da cena pelo `ObsGpuProfiler` — dois marcadores (fontes privadas) nos canais 0 e 2 do
  canvas, com a transição no 1; a thread de vídeo desenha os canais em ordem e os marcadores abrem
  e fecham uma consulta `GL_TIME_ELAPSED`, lida 8 quadros depois sem esperar a GPU (nada segura o
  contexto gráfico; o `gs_timer` da libobs devolve 0 no OpenGL do macOS e o perfilador de fontes
  não mede GPU no OpenGL); custo do quadro = o maior entre esse tempo de GPU e o quanto o tique da
  thread de vídeo subiu sobre a base; quadros = tiques, atrasados (`obs_get_lagged_frames`) e
  pulados pelo encoder (`video_output_get_skipped_frames` do vídeo do canvas); CPU do processo
  menos a base. Como o canvas sai na cadência do program, a CPU é levada para a taxa do formato
  (o custo por quadro já é por quadro). Cancelar, fechar ou `obs_reset_video` (troca de formato,
  outro preset com outro formato) param a saída, soltam encoder, cenas e canvas na hora e avisam
  `performanceTestFinished(false)`. `tests/tst_obsperformance` (build com libobs) roda um formato
  curto (tempo de GPU medido, encoder ligado até o fim, também em ProRes), cancela (o program fica
  igual) e troca o formato no meio.

## Presets: mídias

- Campos de arquivo de um input, num lugar só: `MediaPaths` (`settings.file` de Imagem, Vídeo e
  Slides; `file` de cada item de `settings.items` da Lista). Arquivos faltando (`MissingMedia`),
  "Localizar…", caminhos relativos e empacotar passam todos por ele: um tipo novo que guarde
  arquivo entra ali e ganha tudo isso.
- **Caminhos no `.take`:** absolutos ou relativos à pasta do `.take` (`/` em qualquer sistema).
  `PresetFiles::save` grava relativo só o que está numa pasta de mídias empacotadas logo dentro
  da pasta do `.take` (`<qualquer nome> - mídias/`, `MediaPackPlan::isPackedMedia`: a deste preset,
  a de outro salvo ao lado ou a de um `.take` renomeado); todo o resto fica absoluto, mesmo numa
  subpasta comum (copiar só o `.take` para outra pasta do mesmo computador continua valendo). `PresetFiles::load` resolve os relativos contra a
  pasta do `.take`, então o resto do Take só vê caminhos absolutos. Preset antigo (só absolutos)
  abre igual; a versão do formato não mudou (`take: 1`).
- **Localizar…** (`MissingMediaController`, `App.missingMedia`): valida o arquivo escolhido
  (`MediaRelocation::compare`: existe; mesmo tipo de mídia — imagem, vídeo/áudio ou a mesma
  extensão, como PDF; outro nome vale com aviso), troca o caminho em todos os inputs que o usam e
  procura os outros faltando a partir do lugar novo (`MediaRelocation::plan`: mesma estrutura
  abaixo da pasta raiz que mudou, ou o mesmo nome na pasta nova — este só para nomes que o
  projeto não usa em pastas diferentes, para não trocar um "abertura.mp4" pelo outro). Com outro
  nome, o detalhe da grade ("Imagem · logo.png") passa a mostrar o nome novo. Num preset da tela de presets a
  troca é **gravada no `.take` na hora** (`PresetFiles::relocate`: edita o JSON direto com
  `QSaveFile`, sem passar pelo `Project`, para não perder inputs de plugin ausente nem campos de
  versões mais novas); se esse preset é o aberto, os inputs abertos mudam junto. No projeto
  aberto (painel de propriedades; o cartão mostra "ARQUIVO FALTANDO" pelo papel `missingFiles`
  do `InputModel`), o input é trocado no modelo e a fonte recriada no motor; o `.take` muda no
  próximo salvamento. Um input visível agora (program, entrando numa transição, overlay ou camada
  de um deles) não é recriado na hora (`OnAirSourceUpdates`): a Lista que toca não volta ao
  começo; a fonte nova entra quando ele sai do ar, e a tela avisa.
- **Empacotar mídias** (`MediaPackController`, `App.mediaPack`): `MediaPackPlan` lista as mídias
  existentes e o destino em `<pasta do .take>/<nome do .take> - mídias/` (nome fixo, não
  traduzido; nomes iguais de pastas diferentes ganham " (2)"; o que já está na pasta fica como
  está; um arquivo diferente que já existe lá — de outro preset, posto à mão, de um original que
  mudou — nunca é sobrescrito: a cópia ganha o próximo sufixo livre). O espaço livre (`QStorageInfo`, injetável nos testes) é conferido antes. `MediaPackJob`
  roda o `MediaCopier` numa `QThread`: cada arquivo vai para `.part` e só é renomeado inteiro
  (troca atômica), com a data do original; cópia com mesmo tamanho e data (folga de 2 s, do FAT32
  dos pendrives) não é refeita. Cancelar ou erro no meio
  não grava o `.take`; no fim, `PresetsController::saveAsPacked` grava com os caminhos
  empacotados (relativos). O mapa original → empacotado vale só para os próximos salvamentos
  nesse mesmo `.take` (o automático incluso), que nunca copiam nada; um "Salvar como" comum para
  outro arquivo grava os originais, e abrir outro preset esquece o mapa. O projeto
  aberto continua usando os originais (nada é recriado no motor no meio do evento).

## MultiCorder e replay

Opções no preset, junto da gravação (`MultiCorderSettings` dentro de `RecordingSettings`, chaves
`isoInputs`, `isoQuality`, `isoWithRecording`, `replayEnabled`, `replaySeconds` no mapa
`recording` do `.take`; preset antigo sem elas usa os padrões, ids que não abriram saem da lista,
duração fora de 10–120 s é ajustada). Tela: Configurações › Gravação (`RecordingIsoCard`,
`RecordingReplayCard`, `RecordingDiskCard`).

- **Nomes:** o mesmo padrão da gravação, com `{input}` (nome do input limpo para arquivo; "Program"
  na gravação principal) e `{contador}` (001, 002…, o primeiro livre na pasta). ISO sem `{input}`
  no padrão ganha "_{input}"; o replay usa `{input}` = "Replay" e ganha "_{contador}" quando falta
  (`RecordingSettings::FileNaming`, caminho livre por `RecordingController::filePath`). Os ISOs de
  uma partida reservam os caminhos entre si (dois inputs com o mesmo nome: " (2)" ou o próximo
  contador), e as partes da gravação dividida usam o mesmo `{contador}` do primeiro arquivo.
- **Disco:** GB/h pelo bitrate do encoder (`RecordingSettings::videoKbps` + AAC), o mesmo cálculo
  da gravação: ISO "igual ao program" ocupa o mesmo; ProRes 422 Proxy, 45 Mbps. "Cabe
  aproximadamente" divide o espaço livre por program + ISOs; as faixas (< 4 h, < 12 h) vêm do
  `RecordingController::diskLevel`. A memória do replay é a taxa do program × segundos. Na tela, o
  ProRes usa a referência de 1080p30 (45 Mbps); o teto de memória do replay na libobs usa a taxa
  real do formato (`ObsEncoders::expectedVideoKbps`).
- **MultiCorderController** (`App.multiCorder`): lista dos inputs que têm imagem (input só de áudio,
  um Vídeo/áudio com arquivo de som, fica de fora até o MultiCorder gravar WAV), marcar, ligar e
  desligar (botão do rodapé, atalho sem tecla de fábrica, `StartMultiCorder`/`StopMultiCorder`).
  Sem inputs marcados recusa com mensagem. Com "junto com a gravação", REC liga os ISOs quando o
  motor confirma a gravação e os desliga ao parar (um MultiCorder ligado à mão continua, mesmo
  depois de um início do REC que o motor recusou). Input apagado, ou que deixou de ter imagem, sai
  das marcas (e das contas de disco). Abrir outro preset para o MultiCorder (os ISOs gravam as
  cenas dos inputs, que são trocadas); o motor também fecha os arquivos no `loadProject` e fecha
  o ISO de um input apagado (`isoRecordingFailed`), com o nome guardado na partida.
- **ReplayController** (`App.replay`): com `replayEnabled`, pede o buffer ao motor; mudar a duração
  ou a qualidade para e religa depois da parada confirmada. Um pedido que o motor recusou só é
  tentado de novo quando muda (ou a opção é desligada e religada). `save()` (F9, `SaveReplay`)
  escolhe o nome livre e o aviso "Replay salvo: <arquivo>" sai por `App.notice` (`NoticeBanner`,
  some sozinho); o arquivo aparece em "Gravações recentes". Um save de cada vez: o segundo antes
  do aviso do primeiro é recusado (o nome livre só existe depois do primeiro arquivo).
- **No ar:** o `OnAirWatch` conta o MultiCorder como no ar (fechar pergunta, formato travado). O
  replay não trava nada: para trocar o formato o motor para o replay, troca e religa
  (`ObsVideoReset`, perde só os segundos guardados), e fechar não pergunta, porque não há arquivo
  em andamento.
- **Webhooks:** `recording.*` continuam só do program; o MultiCorder e o replay aparecem na API
  (eventos `multiCorder` e `replay`).
- **libobs:** `ObsIsoRecorder` cria, por input, `obs_view_create` → `obs_view_set_source(view, 0,
  cena do input)` (a cena de fora do `ObsInputScenes`: o input com as camadas dele, sem
  transições, overlays nem FTB) → `obs_view_add2(view, &ovi)` com o `obs_video_info` do program →
  encoder de vídeo (`ObsEncoders::createVideo`, o mesmo id e configuração do `ObsRecorder`) com
  `obs_encoder_set_video` no vídeo do view → `ffmpeg_muxer` (MP4/MOV fragmentado). O som é um AAC
  da mixagem 0 (o som do program, como no vMix), o mesmo da gravação. Parar:
  `obs_output_stop` em todas; quando a última avisa "stop", solta saída e encoder, faz
  `obs_view_set_source(view, 0, nullptr)`, `obs_view_remove` (a libobs libera o vídeo na thread
  de render) e `obs_view_destroy`. O view segura a cena: `dropInput` (input apagado) e `abort`
  (outro preset) fecham com `obs_output_force_stop` antes de a cena sair. `ObsReplayBuffer` usa
  `replay_buffer` com `max_time_sec` e `max_size_mb` (2× a estimativa pela taxa real + 64 MB);
  salvar troca `directory`/`format`/
  `extension` da saída (o nome escolhido pelo Take, com % escapado) e chama o proc `save`; o sinal
  `saved` leva ao `get_last_replay`, e o caminho chega na thread do Qt. Sem `saved` em 20 s, falha.
  Encoders do program: `ObsProgramEncoders` é o dono único do encoder de vídeo (por codec e taxa) e
  do AAC; gravação e replay com a mesma qualidade usam o mesmo encoder (como o OBS), e outra
  qualidade com o atual em uso ganha um só para si. Depois de `obs_reset_video` os guardados são
  esquecidos (a libobs não troca o vídeo de um encoder já usado). `tests/tst_obscaptures` (só no
  build com libobs, um .app com a libobs dentro) grava ISO, salva replay, confere o ISO de um input
  apagado e de outro preset, dois saves seguidos e o encoder compartilhado.

## Atalhos de teclado e controladores MIDI

Uso para o operador: [ATALHOS.md](ATALHOS.md).

- `Shortcut` (core): entrada → função, número (posição na grade ou canal), input e transição. A
  entrada é uma tecla em texto portável do `QKeySequence` ("Ctrl+1", "Space") ou um gatilho MIDI
  ("midi:note:1:60:APC mini mk2", `MidiMessage::toTrigger`), no mesmo campo `keys`: gravação,
  conflito, escopo e a prioridade do preset valem igual para os dois, sem caminho paralelo. Os
  padrões estão em `Shortcut::defaults()`.
- Link `take://open?preset=<nome>` ([API.md](API.md), "Abrir o Take por link"): o esquema é
  registrado no `Info.plist` (`CFBundleURLTypes`) e o macOS entrega o link como `QFileOpenEvent`.
  `IncomingLinks` (app, criado no `main.cpp` antes do motor) junta os caminhos de chegada;
  o `OpenUrlEventFilter` dele guarda os links até a
  interface existir e os passa ao `PresetLinkController`. `OpenLink` (core) valida a URL, que vem
  de fora: só `take://open`, tamanho limitado, nome sem caracteres de controle e usado apenas para
  comparar com os nomes dos presets recentes (nunca como caminho). O controlador decide: preset
  conhecido abre pelo mesmo `PresetsController::openPreset` da tela de presets; o que já está
  aberto não é recarregado; nome ausente ou desconhecido pede a tela de presets; com algo no ar
  (`OnAirWatch`) o preset não é trocado e sai um aviso. O QML (`PresetLinkConnections.qml`) só traz a janela para
  frente e abre/fecha a tela de presets pelos sinais.
  Windows e Linux: o sistema inicia outro processo com o link como argumento. `LinkRelay` (app)
  acha o link nos argumentos e o entrega por socket local (`QLocalServer`, só deste usuário, uma
  linha por conexão, tamanho limitado) ao Take que já escuta; o segundo processo sai antes de
  criar motor ou janela. Sem ninguém escutando, o próprio processo abre o link. O registro do
  esquema fica em `UrlSchemeRegistration` (platform): no Windows grava em
  `HKCU\Software\Classes\take` ao iniciar; no Linux é o `MimeType` do `.desktop`. O código do
  Windows foi escrito sem máquina Windows para compilar e testar: a escrita das chaves tem teste
  (num `QSettings` de arquivo), a abertura pelo navegador no Windows ainda precisa ser conferida.
- `ShortcutKeyFilter` (app): filtro de eventos instalado na aplicação no `main.cpp`. Vê a tecla
  na janela, ignora repetição, modificador sozinho e o Shift de símbolos ("?"), e deixa passar o
  que é do foco (campo de texto, botão ou T-bar com foco de teclado).
- `ShortcutController` (`App.shortcuts`): gerais no `QSettings`, do preset em `Project.shortcuts`
  (o do preset vale primeiro), gravação de teclas, conflitos e a lista para o QML. Fica suspenso
  enquanto `ModalState.active`.
- `ShortcutRunner`: executa a função pelos controladores do switcher. Parar gravação ou
  transmissão emite `stopConfirmationRequested` e a tela principal mostra a confirmação.
- Dica nos botões: `TButton.shortcutAction` mostra o atalho no tooltip e na acessibilidade
  (só teclas; pads MIDI não entram na dica).
- `MidiInput` (platform): porta de entrada MIDI. `MacMidiInput` usa o CoreMIDI (cliente, porta
  MIDI 1.0 ligada a todas as fontes; a cada `kMIDIMsgSetupChanged` refaz as ligações, então um
  aparelho que volta funciona sem o operador fazer nada) e repassa os bytes da thread do CoreMIDI
  para a principal. `NullMidiInput` nas outras plataformas, nos testes e com `TAKE_NO_DEVICES`.
  O aparelho é identificado pelo nome (`kMIDIPropertyName` do device), que sobrevive a reconexões.
- `MidiPressDetector` (core): quais bytes contam como "apertou o pad" — nota ligada com velocidade
  > 0 e CC que passa da metade (< 64 → ≥ 64), para fader ou knob não disparar a cada passo.
- `MidiController` (`App.midi`): liga a porta ao `ShortcutController::handleMidi` (executa ou
  grava, igual a uma tecla; vale com o Take em segundo plano, mas não com diálogo aberto) e
  lista os aparelhos para a seção "Controladores detectados" (conectados e os desligados que
  ainda têm atalhos). Stream Deck e X-keys (HID) ficam para a etapa 5, desligados na tela.

## Painel de propriedades

As abas Imagem, Posição, Áudio e Camadas ficam no `Input` (`ImageAdjust`, `Placement`,
`InputAudio`, `InputLayer`) e chegam ao motor por comandos próprios (`setInputImage`,
`setInputPlacement`, `setInputAudio`, `setInputLayers`): mudar uma aba não recria a fonte, então
uma câmera no ar não pisca. Só configuração da fonte e texto passam por `updateInput`.
Gatilhos (`Trigger`) não vão ao motor: o `TriggerController` observa o program e age pelos
controladores de overlay e de saídas. Ao remover um input, `InputsController` tira dos outros
as camadas e os gatilhos que o usavam.

## Prévia ao vivo do Adicionar input

A coluna da direita do diálogo mostra o rascunho como ele vai ficar, antes de adicionar.

- `AddInputDialog.qml` manda o rascunho a `App.draftPreview.show` quando abre e a cada mudança,
  e chama `clear` ao fechar (cancelar, Esc, × ou depois de adicionar). `DraftPreview.qml` só
  mostra o estado (`status`, `problem`, `feed`) e a `ThumbnailView` com `VideoTarget.Draft`. O
  cabeçalho segue os mockups pelo `feed` (`DraftPreview::feedOf`): câmera/tela/rede "PREVIEW AO
  VIVO" com "Recebendo"/"Sem sinal"; imagem/vídeo "PREVIEW" com "Só aqui, não vai ao ar"; os
  outros "PREVIEW AO VIVO"; sem prévia ao vivo, só "PREVIEW".
- `DraftPreviewController` aplica as regras (com teste em `tst_draftpreview`): debounce de
  300 ms; só manda ao motor quando a fonte muda (`DraftPreview::sameSource`: digitar o nome não
  recria a câmera); sem nada escolhido, fonte que não abre (`InputDraft::validateSource`, a mesma
  regra do Adicionar, sem a do nome), tipo sem prévia (plugin) ou motor sem `supportsDraftPreview`,
  solta a fonte na hora e não cria outra; `clear` e o destrutor soltam.
- Aparelho já em uso: uma câmera que já é input do projeto (`DraftPreview::sharedCapture`, mesmo
  `device`) não abre segunda sessão AVCapture (placas de captura e câmeras exclusivas podem falhar
  ou reconfigurar a câmera que está no ar). O estado vira `Sharing` e a prévia mostra a miniatura
  daquele input (`sharedInput`).
- `Engine::setDraftPreview(Input)` / `clearDraftPreview()`: uma fonte temporária fora do projeto
  (não entra no `InputModel`, na grade, em program/preview/overlays/multiview/gravação nem no
  mixer; sem som). Aparece em `DisplayTarget::Kind::Draft` e na miniatura `DraftThumbnailKey`.
  `supportsDraftPreview()` deixa a `ThumbnailView` da prévia pedir quadros mesmo quando o motor
  não faz as outras miniaturas.
- Miniatura (~10 fps) e não `VideoSurface`: o diálogo é modal e o `ModalTracker` suspende as
  janelas nativas enquanto ele está aberto. O `ObsDisplays` também sabe desenhar `Draft`.
- `SimulatedEngine`: quadro desenhado por `SimulatedDraftFrame` (imagem e título de verdade;
  câmera, tela, vídeo e slides como cartão com a fonte escolhida).
- libobs: `ObsDraftPreview` (ver tabela abaixo). A cena do rascunho recebe `obs_source_inc_showing`
  (visão auxiliar: "showing", nunca "active", então fora da mixagem e das saídas) e o par
  `dec_showing` no `clear`; sem isso o `ffmpeg_source` não toca. Vídeo em loop e mudo, iniciado
  por `obs_source_media_restart` (com `restart_on_activate` a fonte só começaria ao ficar ativa).
  Como `obs_source_update` só vale no tick seguinte, depois das ações de mídia, cada `update`
  aplicado numa mídia do rascunho a recomeça (senão o item de vídeo da Lista ficaria parado).
  Câmera passa pelo `ObsDeviceGate` e só fica aberta enquanto o diálogo está aberto; camadas e
  gatilhos do rascunho são ignorados. `tst_obsdraftpreview` cobre imagem, título, vídeo, Lista
  com vídeo, isolamento (mostrada mas não ativa, fora dos canais, todo áudio mudo e sem
  monitoramento) e limpeza, com `tests/fixtures/azul-com-som.mp4`.
- Ainda não: tocar/pausar e voltar ao início do vídeo do rascunho (botões desligados sob a
  prévia); prévia de Bíblia e Hinário (plugins: "A prévia aparece no cartão depois de
  adicionar"); a câmera em uso só foi validada no FakeEngine, falta conferir com aparelho real.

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
| MultiCorder (ISO)      | por input: `obs_view` com a cena do input + `obs_view_add2` (vídeo próprio) + encoder de vídeo + `ffmpeg_muxer`; o AAC do program para todos |
| Teste de desempenho    | por formato, `obs_canvas_create_private` (mix próprio no formato) com cenas de teste e `fade_transition`, encoder da gravação + `ffmpeg_muxer` para .mov temporário; tempo de GPU por consultas `GL_TIME_ELAPSED` entre marcadores nos canais do canvas (`ObsGpuProfiler`), `obs_get_average_frame_time_ns`, quadros atrasados/pulados, `os_cpu_usage_info` |
| Replay                 | `replay_buffer` (obs-ffmpeg) com os encoders do program (`ObsProgramEncoders`); `save` e `get_last_replay` pelo proc_handler |
| Chave de transmissão   | Keychain do macOS (`KeychainSecretStore`), pelo id do destino |
| Tela cheia (telão)     | janela Qt no monitor escolhido renderizando o canal de saída  |
| Multiview              | janela Qt com um `obs_display` por quadro (program, preview, inputs) |
| NDI / SDI / câm. virtual | etapa 4: `obs_output` dos plugins (DistroAV, DeckLink) e `virtualcam_output`, um por saída externa |
| Preview no app         | `obs_display` desenhando dentro de um item QML (janela nativa) |
| Prévia do "Adicionar input" | cena própria fora das cenas dos inputs (`ObsDraftPreview`, um `ObsInputScenes` só dela, mesma `ObsSourceFactory`), nunca num canal de saída; fontes mudas e sem monitoramento |

## Roteiro

1. **Interface** (feito): janela principal, motor simulado, saída em tela cheia.
2. **Motor libobs** (feito, falta conferir com dispositivos): `ObsEngine`, cenas por input, transições reais (Fade, Wipe; Merge e Stinger como fade até existirem as configurações delas), overlays nos canais 1–4, FTB com fade, preview e program em janelas nativas, miniaturas reais na grade (render fora da tela), gravação em MP4 fragmentado, câmera padrão do sistema, microfone padrão no mixer com medidor, volume, mudo e Master. Falta conferir na tela: imagem da câmera, áudio do microfone e um arquivo gravado.
3. **Adicionar input e propriedades** (em andamento): feito: diálogo "Adicionar input" (casca A), formulários de Câmera, Captura de tela, Imagem, Vídeo/áudio, Lista/Playlist, Slides PDF e Título (texto), prévia ao vivo no diálogo (seção "Prévia ao vivo do Adicionar input" acima), painel de propriedades ao vivo (nome, abas, configurações, duplicar, remover). Lista e Slides usam uma sequência de mídia (SequenceCursor + ObsSequencePlayer; páginas do PDF por SlideDeck com cache), com posição e setas ‹ › no cartão. Falta: controles do vídeo e prévia dos plugins (Bíblia, Hinário) no diálogo, NDI/SRT, Navegador (precisa da libobs compilada por nós), PowerPoint direto (hoje: exportar PDF). Painel de propriedades com as abas Imagem (cor, chroma key), Posição (zoom, pan, rotação, recorte, posições prontas), Áudio (ganho, atraso, noise gate, compressor; buses, equalizador e solo na etapa 4), Camadas (até 10 inputs por cima, sem ciclos) e Gatilhos (overlay, gravação e webhook ao entrar/sair do ar).
4. **Configurações e transmissão** (em andamento): feito: presets `.take` (JSON versionado por `ProjectSerializer`, tipos de input pelo nome), tela de presets (novo, modelos, abrir arquivo, recentes, abrir ao iniciar, arquivos faltando com "Localizar…"), "Salvar preset" e Cmd+S com "Empacotar mídias junto", salvamento automático a cada 5 min (ver "Presets: mídias" acima). Configurações (casca B) com Geral (idioma, pasta de mídia, abrir ao iniciar, confirmar ao fechar, impedir repouso) e Transmissão: até 3 destinos RTMP/RTMPS ao mesmo tempo (YouTube, Facebook, personalizado), cada um com qualidade, encoder e áudio próprios (`ObsStreamer`, uma saída e encoders por destino), reconexão automática e gravar junto. As chaves ficam no Keychain (`SecretStore`), nunca no preset. Gravação: qualidade (H.264 alta/econômica, HEVC, ProRes 422 Proxy), MP4/MOV, pasta, nome com {preset}/{data}/{hora}, divisão por tamanho ou tempo (partes nomeadas pela libobs), espaço em disco e gravações recentes (`RecordingController` monta o `RecordingTarget`; `ObsRecorder` escolhe o encoder pelo codec, de preferência VideoToolbox). MultiCorder (ISO) e replay (ver "MultiCorder e replay" abaixo). Falta: login na conta do YouTube (evento agendado), NDI/SDI/câmera virtual na libobs (a tela de Saídas externas e multiview já existe), tema claro, verificar atualizações.
5. **API** (em andamento): feito o núcleo em `src/api` (ver "API" abaixo e [API.md](API.md)): WebSocket (porta 4600) com hello e token, funções no estilo do vMix, state e eventos; HTTP (4601) com `/api/v1/function` e `/api/v1/state`; token principal no Keychain; clientes conectados com desconectar; tela Configurações › API e WebSocket (`ApiSettingsPage.qml`; os itens que faltam aparecem desligados). Webhooks (ver "Webhooks" abaixo e [WEBHOOKS.md](WEBHOOKS.md)): feito o núcleo em `src/webhooks` (catálogo de eventos, envelope assinado com HMAC-SHA256, fila com tentativas 10/30/90 s, pausa automática após 3 falhas, histórico de 50 entregas por 7 dias, teste e reenvio, ação de gatilho "Enviar webhook"); telas Configurações › Webhooks e Novo/Editar webhook. Eventos de plugins (`hymn.changed` do Meu Hinário) chegam aos webhooks e à API pelo `PluginEventBridge`; `bible.changed` espera um plugin de Bíblia. Permissões por token (tokens extras por aparelho, Leitura/Inputs/Transmissão/Áudio, revogar) e pareamento do app mobile por código de 6 dígitos (ver "API" abaixo). Falta: obs-websocket v5 (porta 4455), QR do pareamento (chega com o app Take Remoto), funções de áudio na API.
6. **Plugins** (em andamento): feito o núcleo (contrato, registro, Configurações › Plugins, ações em atalhos e gatilhos, quadro de plugin no motor) e o plugin do Meu Hinário (conta por código, cache offline, busca, apresentação compartilhada entre inputs, cartão, aba, janela Hinário). Falta: fonte web local (panel.html por obs-browser), plugins externos em processo separado. Hinário e Bíblia não são tipos de input do Take; vêm por plugin.

## API

Para quem integra: [API.md](API.md). Por dentro (`src/api/`):

- `ApiFunctions`: funções por nome (Cut, QuickPlay, PreviewInput, OverlayInput1In...), sem rede,
  pelos mesmos controladores dos botões e atalhos. Input por número na grade, nome ou `id:<InputId>`
  (`ApiInputs`). Função nova = uma linha na tabela de `ApiFunctions`, com a permissão que exige;
  `execute()` recebe as permissões do token e responde `forbidden` sem rodar nada.
- `ApiState`: `state()` e os eventos (program, preview, overlays, ftb, recording, streaming,
  inputs), emitidos só quando o conteúdo muda. Evento novo = uma linha na tabela de `ApiState`.
- `ApiProtocol`: mensagens JSON com `type` e `id` de pedido (`function`, `state`, `ping`; respostas
  `result`, `state`, `pong`, `error`). Tipo novo (ex.: os de plugins externos) = um handler na
  tabela, com a permissão que exige (`state` → Leitura), sem mexer no servidor. Antes do hello,
  `parseGreeting` separa `hello` de `pair`.
- `WebSocketApiServer`: QWebSocketServer sem TLS sobre um QTcpServer próprio (sabe quando a
  porta está ocupada). `hello` com token em até 5 s, senão fecha com 4001; até 32 clientes
  autenticados e 8 esperando o hello (o mais antigo sai); frame e mensagem de até 4 KB antes do
  hello e 64 KB depois. A conexão guarda o id do token e lê as permissões dele a cada pedido;
  eventos vão aos autenticados com Leitura. Conexão fechada pelo servidor não executa mais
  nada; ping a cada 15 s derruba quem sumiu. `disconnectToken` derruba quem usa um token.
- `HttpApiServer`: QHttpServer em `/api/v1/function` e `/api/v1/state` (GET/POST), token por
  `Authorization: Bearer` ou `token=`; 401 sem token, 403 sem a permissão, 400 se a função
  falha. Sem CORS. Sem pareamento.
- `ApiPermissions`: as colunas Leitura, Inputs, Transmissão, Áudio (`QFlags`, chaves `read`,
  `inputs`, `broadcast`, `audio`), o modelo "App mobile". Permissão nova = uma linha na tabela.
- `ApiTokenRegistry` (`App.api.tokens`): o principal e os tokens extras (`ApiClientToken`:
  nome, permissões, criado, último uso); `authenticate` compara com todos, sempre todos, em tempo
  constante; criar, renomear, mudar permissão, revogar (sinal `revoked` → o `ApiController`
  derruba as conexões). `ApiTokenStorage`: metadados no QSettings ("api/tokens/<id>/…"), segredo
  no `SecretStore` ("api/tokens/<id>"); na memória só o SHA-256 e a máscara. `ApiTokenModel`
  (`src/models`) é a tabela.
- `ApiPairing` (`App.api.pairing`): código de 6 dígitos, 5 min, uso único, relógio injetável;
  5 erros no último minuto (todas as conexões) trancam tudo, e o WebSocket fecha a conexão com
  3 erros. O par certo vira um token extra com as permissões do "App mobile".
- `ApiToken`: token principal no `SecretStore` ("api/token"), 32 bytes de
  `QRandomGenerator::system`, comparado em tempo constante. Trocar derruba quem usava o principal. Cofre
  que não deixa ler (`SecretStore::lookup` → `Failed`) nunca leva a gerar outro token por cima:
  os servidores ficam parados com status.
- `ApiController` (`App.api`): `ApiSettings` no QSettings do computador (não no preset), liga os
  servidores, status ("Porta 4600 em uso" sem derrubar o app), endereço, token mascarado,
  `ApiClientModel`.

## Webhooks

Para quem integra: [WEBHOOKS.md](WEBHOOKS.md). Por dentro (`src/webhooks/`):

- `Webhook` (domínio): destino, método, eventos, tentativas, intervalo, tempo limite, pausa
  automática, cabeçalhos extras; `toMap`/`fromMap` e `problem()` (URL só http/https e sem
  usuário:senha, eventos do catálogo, cabeçalhos sem CR/LF e sem Content-Type/User-Agent/X-Take-*).
- `WebhookStore`: a lista no QSettings do computador ("webhooks/list", sem segredos);
  `WebhookSecrets`: segredo HMAC (`whsec_`, 32 bytes de `QRandomGenerator::system`) e valores dos
  cabeçalhos no `SecretStore` (`webhooks/<id>/secret`, `webhooks/<id>/header/<n>`). Os segredos
  são lidos ao carregar e ficam em memória: o envio (thread da interface) não espera o Keychain.
- `WebhookEvents`: eventos do próprio Take (nome técnico, grupo, rótulo, quando, exemplo).
  Evento novo = uma linha na tabela + quem o emite. `WebhookCatalog` é o catálogo da tela: os do
  Take mais os declarados pelos plugins ativos; `hymn.changed`/`bible.changed` aparecem
  desligados ("Nenhum plugin ativo publica") enquanto nenhum plugin ativo os declara, e um
  evento assinado de plugin desativado continua no webhook, marcado como indisponível.
- `WebhookEventSource`: um sinal com todos os eventos. `SwitcherWebhookEvents` traduz os eventos
  do `ApiState` (a mesma detecção de mudança da API; compara só ids; a transição do
  `input.program` vem do `SwitcherController`), `OutputWebhookEvents` segue
  o `OutputController` e o `outputStatsUpdated` do motor (reconexão; o `watch_url` de
  `stream.started` é `StreamSettings::watchUrl()`, o endereço público do primeiro destino ligado
  que tem um, ou `null`), `SystemWebhookEvents` os
  presets, `app.started` e o `PerformanceAlarm`. Abrir um projeto (`AppController::openProject`)
  suspende os eventos do switcher: vira só `preset.loaded`.
- `WebhookEnvelope` monta o corpo (ordem fixa das chaves) e a assinatura; `WebhookRequests` os
  cabeçalhos (a URL do histórico sem usuário e com a query mascarada); `WebhookSender` envia com
  `QNetworkAccessManager` (prazo total, nenhum redirecionamento seguido: 3xx é falha, 2 KB de
  resposta).
- `WebhookDispatcher`: fila por webhook (um envio por vez, até 100 esperando somando fila e
  tentativas agendadas), tentativas pela
  `WebhookScheduler` (relógio e agenda injetáveis; nos testes, falsos). `WebhookTester` faz o
  "Enviar teste" fora da fila.
- `WebhookDeliveryLog`: `DeliveryHistory` (JSON em AppDataLocation/webhooks/; com TAKE_SETTINGS,
  numa pasta ao lado do .ini) + `WebhookDeliveryModel`.
- `WebhookController` (`App.webhooks`): `WebhookModel`, entregas do escolhido, catálogo,
  cadastro com validação, teste, reenvio (só de entrega terminada), segredo, pausa automática;
  descarta o resultado de envios de um webhook já apagado. Implementa `WebhookTriggers`
  (src/controllers) para o `TriggerController` (`Trigger::Action::SendWebhook` com o id do
  webhook; sem o webhook neste computador o gatilho é ignorado e a aba Gatilhos avisa).
- Telas: Configurações › Webhooks (`WebhooksPage.qml`: `WebhookList`, `WebhookDeliveriesCard`
  com a tabela e o payload) e o diálogo Novo/Editar (`WebhookDialog.qml`, rascunho em
  `WebhookDraftState`, validado por `App.webhooks.problem`). `--open=webhook-new` abre o diálogo.

## Plugins

Desenho completo em [plugins/SISTEMA-DE-PLUGINS.md](plugins/SISTEMA-DE-PLUGINS.md). Em resumo:

- `src/plugins/api/` é o contrato (`TakePlugin`, `PluginHost`, tipos simples). O alvo CMake
  `take_plugin_api` só expõe isso; plugins em `plugins/` linkam só nele, nunca no resto do Take.
- `src/plugins/host/` tem o `PluginRegistry` (App.plugins: ativar em Configurações › Plugins,
  tipos para o "Adicionar input", ações, janelas) e o `PluginContext` (o host de cada plugin,
  com escopo de inputs, segredos `plugin/<id>/` e pasta própria).
- Input de plugin é `InputKind::Plugin` com `settings` {plugin, type, state}. O plugin guarda
  o estado (`setInputState`, sem recriar a fonte) e entrega um quadro (`setInputFrame`), que o
  motor troca na mesma fonte (`Engine::setInputFrame`; no `ObsEngine` um `image_source`).
  Plugin ausente: o input fica intacto no preset e o cartão avisa.
- Ações de plugin entram em atalhos (`Shortcut::Action::PluginAction`, chave "plugin:<id>")
  e gatilhos (`Trigger::Action::PluginAction`) pela interface `PluginActions`. As setas → / ←
  valem para o input de plugin no ar (program ou, se o program não tem itens, overlay).
- Eventos de plugin: declarados em `Manifest::events` e publicados com
  `PluginHost::publishEvent` (o `PluginContext` recusa nome não declarado, nome do Take
  (`Services::isReservedEvent`) e dado que não vira JSON; formato do nome em `core/EventName`,
  o mesmo dos webhooks; o `PluginRegistry` só aceita de plugin ativo e dono do nome, regras em
  `PluginEventRules`). O `PluginEventBridge` (src/app) leva os declarados ao catálogo dos
  webhooks e cada evento publicado aos webhooks (`WebhookController::publishExternal`) e à API
  (`ApiState::publishExternal`, com o nome declarado).
- O primeiro plugin, Meu Hinário, está em `plugins/meuhinario/` ([MEU-HINARIO.md](plugins/MEU-HINARIO.md)).

## Licença

A libobs é GPL v2. Como o Take vai linkar a libobs, o aplicativo desktop também será GPL v2. Apps separados que só conversam pela rede (app mobile, painéis) podem ter licença própria.
