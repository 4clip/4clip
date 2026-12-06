# Arquitetura do 4clip

## Camadas

```
QML (qml/)                         apresentação, fiel a design/mockup
   │  lê propriedades e chama Q_INVOKABLE de App.<área>
AppController (src/app/)           raiz de composição (singleton `App`): cria, liga, abre projetos
   ├─ InputsController             adicionar, editar, duplicar, remover inputs (rascunho → InputDraft);
   │    (InputSecrets)             senha do SRT no Keychain, "Reconectar" de um Stream
   │    (CameraCatalog)            câmeras do sistema guardadas, lidas em segundo plano; nomes
   │                               repetidos numerados ("USB Video (2)"); a câmera livre
   ├─ FileDropController           arquivos arrastados do Finder/Explorer → um input por arquivo
   │    (DroppedFiles)             (tipo pela extensão; usa newDraft/add do InputsController)
   ├─ InputSignalWatch             sinal dos inputs Stream e NDI (motor → papel `signalState`); caiu/voltou/falhou
   ├─ NdiDiscoveryController       fontes NDI na rede para a aba NDI do "Adicionar input": procura
   │    (NdiSourceModel)           só com a tela aberta e com o runtime pronto; lista por diferença
   ├─ DraftPreviewController       prévia ao vivo do "Adicionar input": debounce, um rascunho
   │    (DraftPreview)             por vez, validação, limpeza ao fechar, recarregar
   │    (DraftMediaTransport)      tocar/pausar e voltar ao início do vídeo do rascunho
   ├─ BrowserController            input Navegador: recarregar a página (botão, API)
   ├─ BrowserInteractionController "Permitir interação": mouse e teclado na página (prévia do
   │                               rascunho, modo Interagir de um input), quando aceitar
   ├─ SwitcherController           preview, program, transições, T-bar, FTB
   ├─ TransitionsController        os 4 botões de transição (tipo, duração, Wipe, Stinger);
   │                               Stinger sem vídeo vira Fade (PlayableTransition)
   ├─ StingerPreload               quais stingers do preset o motor abre antes do 1º uso
   ├─ OverlayController            overlays 1–3
   ├─ OutputController             gravação, transmissão, tela cheia no telão
   ├─ ExternalOutputController     saídas externas 1–4: fonte, destino (monitor, janela, NDI,
   │    (OutputRouting,            SDI, câmera virtual), ligada; regras de monitor
   │     EngineOutputSync,
   │     ExternalOutputModel)
   ├─ MultiviewController          layout, quadros, relógio, tally, nomes e quais quadros têm
   │                               medidor (MultiviewModel)
   ├─ InputMeterFeed               níveis de áudio por input: junta os pedidos dos consumidores
   │                               e manda a união ao motor (setMeteredInputs)
   ├─ MultiviewMeters              medidores dos quadros do multiview: pede ao InputMeterFeed e
   │                               leva os níveis ao MultiviewModel (PGM: o maior entre Master e
   │                               o input no ar)
   ├─ StreamingController          destinos de transmissão (chaves no SecretStore; endereço
   │                               público opcional por destino, o `watch_url` de stream.started)
   ├─ StreamConnectionTest         "Testar conexão" de cada destino: aperto de mão do RTMP sem
   │    (RtmpProbe)                publicar nem mandar a chave (TLS no RTMPS)
   ├─ RecordingController          formato, pasta, nome e divisão da gravação (e as opções
   │                               do MultiCorder e do replay, que ficam no mesmo RecordingSettings)
   ├─ MultiCorderController        MultiCorder (ISO): inputs marcados, ligar/desligar, junto com REC
   ├─ ReplayController             replay: liga/desliga com a opção do preset, salvar (F9, API)
   ├─ AudioSettingsController      Configurações › Áudio: monitoramento, sincronia, mono, referência,
   │    (AudioOutputGuard,         buses A–E (nome, ativo, saída física), fones; saídas que somem
   │     AudioDeviceWatch)         ou ficam caladas; padrões de novos inputs (mudo das câmeras;
   │                               "segue vídeo" só guardado), lidos pelo InputsController
   ├─ AudioRouting                 envio dos canais do mixer ao Master e aos buses ativos; uso dos buses
   ├─ AudioChannelsController      criar, editar (nome, aparelho) e remover canais do mixer; Desfazer;
   │    (AudioChannelNames)        limite de 16; canal novo entra mudo com algo no ar
   ├─ AudioInputWatch              aparelho de cada canal: presente, desconectado (aviso), não
   │    (MicrophoneAccess)         encontrado (preset de outro computador), sem permissão
   ├─ AudioInputProbe              escuta dos aparelhos enquanto o popover do canal está aberto
   │    (AudioInputListModel)      (medidor, "Com som agora", reordena uma vez depois de 3 s)
   ├─ AudioChannelChecks           avisos que não bloqueiam: já usado, som duplicado, microfonia
   ├─ InputAudioState              "som no ar" de cada input (InputSound); faixas de input do mixer
   │    (InputAudioModel)          e o contador "2 no ar" do cabeçalho
   ├─ InputAudioController         volume da faixa e modo do som de cada input; filtro das faixas
   │    (InputStripFilterModel)    (por computador, QSettings mixer/inputFilter)
   ├─ ComputerOutputController     "Som neste computador" (o Aqui do Master): o Master numa saída
   │                               deste computador; nunca no preset (QSettings audio/computerOutput/*)
   ├─ BusOutputUse                 quais destinos e a gravação escolheram cada bus; trava desligar
   │                               um bus que leva o som de uma saída no ar
   ├─ SampleRateController         taxa de amostragem (deste computador; vale ao reabrir)
   ├─ VideoSettingsController      Configurações › Vídeo: formato e processamento do preset (travado no ar)
   ├─ AppPreferencesController     Configurações › Geral: pasta de mídia, confirmar ao fechar,
   │    (MediaFolder, OnAirWatch,  impedir repouso e tema (preferências deste computador, QSettings)
   │     SleepInhibitor,
   │     ThemePreference,
   │     SystemColorScheme)
   ├─ MidiController               controladores MIDI: pads → atalhos, aparelhos detectados
   │    (MidiInput, MidiPressDetector)
   ├─ PresetsController            salvar, abrir, recentes, modelos (.4clip)
   ├─ PresetLinkController         links fourclip://open?preset=<nome> e fourclip://show (OpenLink)
   ├─ SlideConversionController    .pptx/.ppt/.key/.odp do input Slides viram PDF ou imagens no cache
   │    (SlideConversionRunner,    (fila, uma por vez, fora da interface, com andamento; recria a
   │     SlideConverter)           fonte ao terminar)
   ├─ MissingMediaController       "Localizar…" de arquivos movidos (preset fechado ou aberto)
   │    (OnAirSourceUpdates)       recria a fonte de input no ar só quando ele sai do ar
   ├─ MediaPackController          empacotar mídias ao salvar (MediaPackJob, cópia em thread)
   ├─ GroupsController             abas de inputs (criar, renomear, cor, ordem, membros)
   ├─ SmartTabModel                abas inteligentes por tipo (SmartTabs: Câmeras, Mídia, Igreja),
   │                               ligadas no preset, depois das abas do operador
   ├─ CurrentTabController         a aba aberta na grade (App.currentGroup); volta para "Todos"
   │                               quando ela some (apagada, abas inteligentes sem input)
   ├─ OutputHealth                 saúde ao vivo: taxa, quadros perdidos, nível, relógio
   ├─ ProgramLoudness              LUFS do program (EBU R128) e faixa para o operador
   ├─ MediaController              tocar/pausar, ir a um ponto, item anterior/próximo, repetir
   ├─ RundownController            Programação: itens, blocos, horário, seleção e avanço
   │    (RundownEditor, RundownModel, RundownSelection, RundownPlayback, RundownCueOffers,
   │     RundownProblem, RundownSchedule, RundownAirTimer, RundownOverlayCues, RundownDetails;
   │     RundownCues: pedidos de plugin, implementado por PluginRundownCues)
   ├─ PlaylistController           Playlist do rodapé (a do vMix): inputs ao ar sozinhos, cada um
   │    (Playlist, PlaylistModel,  pelo seu tempo, com a transição escolhida; pausa quando o
   │     PlaylistClock)            operador leva outro input ao ar
   ├─ ColorPickerController        conta-gotas do chroma key: quadro cru do input (sem os filtros
   │    (FrameColor, FrameView)    da aba Imagem) e a cor média em volta do clique
   ├─ PerformanceStats             FPS, render, CPU, GPU
   ├─ PerformanceTestController    teste de desempenho: formatos, andamento, recusa no ar, último
   │    (PerformanceTestStore,     resultado deste computador (QSettings)
   │     PerformanceResultModel)
   ├─ ComputerImpact               impacto no computador: GPU/CPU estimadas pelo último teste
   ├─ ApiController (src/api/)     API na rede local: WebSocket, HTTP e obs-websocket, token, clientes
   │    (ApiChannel, ApiFunctions, ApiState, ApiProtocol, WebSocketApiServer, HttpApiServer,
   │     ObsWebSocketServer (src/api/obsws/), ApiClientModel, ApiTokenRegistry, ApiPairing:
   │     permissões por token e pareamento do app mobile)
   ├─ LicenseController (src/licensing/) assinatura deste computador (App.license): licença assinada,
   │    (LicenseDocument, LicenseVerdict, bloqueio só na abertura, avisos, login por código (AccountLogin)
   │     LicenseClock, HttpLicenseServer) e servidor 4clip-conta; ver "Assinatura" abaixo
   ├─ UpdateController             atualização do 4clip: feed assinado, baixar só fora do ar e a
   │    (src/update/)              pedido, instalar ao fechar (docs/ATUALIZACOES.md)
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
                                   InputCatalog (tipos disponíveis), InputDraft (formulário ↔ Input),
                                   DroppedFiles (arquivos soltos → tipo de input)
```

Regras principais:

- **O QML nunca fala com o motor** e nunca decide estado. As regras ficam nos controladores, que têm testes com o `FakeEngine`.
- **O motor só executa e informa.** Trocar o simulado pela libobs não muda comportamento nem interface.
- **Projeto entra por um lugar só:** `AppController::openProject(const Project&)`, chamado pelo `PresetsController` (arquivo `.4clip` lido pelo `ProjectSerializer`, ou um modelo de `ProjectTemplates`). O caminho inverso é `AppController::currentProject()`, que monta o Project a partir dos modelos e do switcher para salvar.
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
| `programLoudness`         | ~5×/s                      | áudio cru do Master do 4clip (`ObsMasterBus`, depois do limiter) medido pelo `LoudnessMeter` (`ObsLoudness`) |
| `sequencePositionChanged` | a cada troca de item       | `ObsSequencePlayer`                                |
| `inputAudioLevels`        | ~20×/s (timer de 50 ms), só com pedido | um `obs_volmeter` por fonte com som do input (`ObsInputMeters`), depois do ganho e dos filtros; silêncio 250 ms depois do último áudio |

Medidores por input (`setMeteredInputs`): o motor só mede os inputs pedidos. O `ObsInputMeters`
fica em `ObsEngine::Parts` logo depois de `scenes` (sai antes das fontes); o callback da libobs
só grava atomics e a identidade de cada fonte é uma referência fraca, conferida a cada leitura
(fonte refeita por update, item da Lista, página do plugin). O medidor não segura a fonte, então
a espera do `ObsSourceRelease` continua valendo. O mudo do input continua medindo (a interface
esmaece); "Áudio da página" ou "Receber o áudio do stream" desligados não contam
(`ObsInputScenes::meteredSources`).

Só o que está no ar toca. O vídeo guarda o ponto onde parou (`ObsMediaResume`, teste
`tst_obsalwayson`): ao sair do ar pausa e, ao voltar, continua de onde estava; parado, no fim ou
nunca tocado começa do início, e o botão de reiniciar recomeça. A fonte nasce com
`restart_on_activate` (para não tocar sozinha ao ser criada) e o `ObsMediaResume` o desliga logo
depois, deixando o `ObsMediaOnAir` no papel dele. Listas e Slides ainda recomeçam o item ao entrar
no ar. Os controles de mídia sob o preview só mostram tempo (os slides trocam de página no preview
normalmente).

Mensagens de erro do motor: o detalhe técnico (função da libobs, código, id interno como
`ffmpeg_muxer`) vai ao log com `qCWarning(lcEngine)`; o texto para o operador (`tr()`) fala na
língua dele, sem "libobs", e só sugere uma ação quando ela resolve. Se a libobs não inicia, o
`main.cpp` abre o 4clip no motor simulado e mostra o motivo; o idioma guardado é aplicado antes
de criar o motor (`createEngineInSavedLanguage`), para o motivo já sair traduzido.

### Fontes que seguram algo exclusivo (`ObsSourceRelease`)

A libobs destrói fontes numa thread própria (`obs_source_destroy_defer`). Ao refazer ou remover
um input, trocar a prévia do Adicionar input ou trocar de projeto ou preset (`clear`, inclusive
o `loadProject` ao encerrar o tour), `ObsInputScenes` solta as fontes na thread do Qt e espera
as que seguram algo exclusivo serem destruídas (`ObsSourceRelease::watch` e
`waitUntilReleased`) antes de abrir as novas:

- **Streams** (com o `fourclip_signal_probe`): um listener novo na mesma porta falharia enquanto o
  antigo a segura.
- **Câmeras** (`ObsCameraTypes`: a lista única dos tipos, usada também pela fábrica para
  escolher o tipo que cria; `macos-avcapture`, `macos-avcapture-fast` e `av_capture_input`
  v1/v2): a sessão AVCapture antiga parando (`stopRunning`, na thread de destruição) enquanto a
  nova do mesmo aparelho abre (`startRunning`) derrubava o app dentro do CoreMediaIO (SIGSEGV
  em `CMIOBaseUnits`), como ao encerrar o tour.

A decisão fica em `ObsSourceRelease::holdsExclusiveResource` (id sem versão do tipo e sonda de
sinal); outro recurso exclusivo entra ali. A espera tem duas etapas: até 1,5 s
(`ReleaseTimeoutMs`) para outra parte do motor soltar a última referência (se não soltar, aviso
no log: o stream tenta a porta de novo sozinho, a câmera não, e o risco do crash continua);
depois a destruição em si (`obs_wait_for_destroy_queue`: fechar a porta, `stopRunning` da
câmera), **sem limite**, porque abrir a câmera nova antes disso derruba o app; destruição que
passa de 1,5 s vai para o log. Custo aceito: essas trocas param a interface pelo tempo que o
aparelho leva para parar (a soma dos `stopRunning`; estimativa de dezenas a centenas de ms por
câmera, ainda não medida: falta conferir com aparelho real, inclusive uma placa USB travada ou
desconectada, que pode segurar a interface por mais tempo). Teste: `tst_obssourcerelease`
(inclusive uma câmera de verdade sem aparelho escolhido, que não abre nada).

## Saídas externas e multiview

`OutputSettings` fica no preset (`outputs` no `.4clip`): as quatro saídas (fonte, destino,
ligada) e o multiview (layout, quadros por layout, relógio, tally, nomes, medidores).

- `OutputRouting` (core) decide onde cada saída ligada vai parar: um monitor recebe uma tela
  cheia só (a saída de número menor fica com ele; a outra mostra "Monitor já usado"), monitor
  escolhido e desligado não abre nada ("Monitor desconectado") e volta sozinho ao ser ligado,
  "segundo monitor (automático)" pega o primeiro monitor livre que não é o do 4clip e, sem
  ele, abre numa janela. Monitores escolhidos pelo nome têm prioridade sobre o automático.
- `ScreenList` (display) é a porta para os monitores: `QtScreenList` no app (id estável =
  nome + número de série), uma lista fixa nos testes. O monitor "do 4clip" (`ScreenInfo::primary`)
  é o da janela principal, não o principal do sistema, para o automático nunca cobrir o operador.
- Monitores e janelas são do 4clip: `OutputWindow.qml` (uma por saída, via `Instantiator` no
  `Main.qml`) abre onde `App.externalOutputs.outputs` manda, com `VideoSurface` para program,
  preview, input ou os quadros do multiview (`MultiviewGrid`). Esc ou fechar desliga a saída.
- NDI, placa SDI/HDMI e câmera virtual são do motor: `Engine::supportsEngineOutput`,
  `startEngineOutput(slot, EngineOutputRequest)`, `stopEngineOutput(slot)` e o sinal
  `engineOutputStateChanged`. O `EngineOutputSync` só manda o que mudou e guarda o estado
  confirmado (iniciando, no ar, falhou). O multiview não vai ao motor (é composto pelo QML), e
  "Tela preta" (ou input apagado) também não: a saída do motor para, nunca manda o program.
  O `SimulatedEngine` simula NDI e câmera virtual; o `ObsEngine` envia NDI (ver "Saída NDI no
  ObsEngine" abaixo), mas ainda não SDI nem câmera virtual (etapa 4: plugin DeckLink, extensão de
  câmera virtual do macOS), e a tela mostra esses dois como indisponíveis.
- NDI: o `EngineOutputRequest::name` é só o nome do sender (`"4clip 3"`); o NDI acrescenta o
  computador. A tabela mostra a estimativa `ESTUDIO (4clip 3)` (`EngineOutputSync::displayName`).
  O nome é pelo número da saída, para o receptor não perder a fonte quando ela muda.
- Por que um destino do motor está indisponível: `EngineOutputSync::unavailableReason` devolve
  uma chave (`""`, `"ndiMissing"`, `"ndiIncomplete"`, `"engine"`) que vai em `reason` nas escolhas
  de `destinations` e no papel `reasonKey` das linhas; o QML (`OutputLabels`, `OutputStatus`)
  transforma em texto, para o idioma trocar ao vivo. Sem o NDI instalado, `NdiInstallHint.qml`
  aparece abaixo da tabela com o botão que abre a página do NDI Tools.

## NDI: runtime carregado em execução (`src/ndi`)

O 4clip nunca linka a libndi nem a leva dentro do 4clip.app: o SDK do NDI tem licença própria e
proprietária, e o 4clip pretende ser GPL v2 (ver "Licença"). O `NdiRuntime` carrega, uma vez ao
criar o `ObsEngine` (`ObsEngineNdi.cpp`), a biblioteca que o usuário instalou (`QLibrary`), como
fazem o vMix e o DistroAV. Instalar o NDI com o 4clip aberto pede reabrir (sem "procurar de novo").

- `NdiLibraryPaths::standard()` (função pura do ambiente) dá a ordem no macOS:
  `$NDI_RUNTIME_DIR_V6`, `$NDI_RUNTIME_DIR_V5`, `/usr/local/lib`, o SDK em
  `/Library/NDI SDK for Apple/lib/macOS` e a `libndi.dylib` comum do "NDI Scan Converter.app" (NDI
  Tools 6). Nunca as `libndi_advanced.dylib` (NDI Advanced SDK, outra licença). Só as variáveis
  oficiais da NDI valem; os testes passam o caminho pelo construtor (`ObsEngineOptions::ndiLibraries`).
- `NdiLibrary` abre uma candidata e resolve os símbolos por uma tabela (obrigatórios e opcionais),
  sem `NDIlib_v6_load`. `NdiRuntime` fica com a primeira que existe, abre, tem os obrigatórios,
  aceita a CPU (`NDIlib_is_supported_CPU`) e inicia (`NDIlib_initialize`); chama `NDIlib_destroy` no
  fim. Uma biblioteca que abriu nunca é descarregada (só a que falhou na resolução).
- Estado em `RuntimeState` (`src/engine/RuntimeState.h`, incluído pelo `Engine.h`, sem NDI no
  nome): `NotInThisEngine`, `Missing`, `Incomplete`, `Ready`, por `Engine::ndiRuntime()`. O
  `SimulatedEngine` diz `Ready` (com `FOURCLIP_SIMULATED_NDI=missing|incomplete` finge o NDI ausente ou
  antigo, para conferir as telas sem o NDI; nenhuma biblioteca é aberta); o `FakeEngine` é
  configurável (e, sem `Ready`, não suporta NDI).
- `src/ndi/NdiAbi.h` tem declarações **próprias** do C API (nomes, assinaturas e layouts, com
  `static_assert` de tamanho), sem copiar os headers do SDK. Com `-DFOURCLIP_NDI_SDK_DIR="/Library/NDI
  SDK for Apple"` o `NdiAbiCheck.cpp` confere tudo contra os headers oficiais (só compila, não vai
  para o app). Não existe opção de build com/sem NDI: a detecção é sempre em execução.
- `cmake/Info.plist.in` declara `_ndi._tcp` em `NSBonjourServices` (sem isso o macOS 15+ bloqueia o
  anúncio e a descoberta do NDI). O 4clip é assinado ad-hoc, sem hardened runtime: carregar a dylib
  de outro Team ID funciona. Com hardened runtime (notarização) vai precisar do entitlement
  `com.apple.security.cs.disable-library-validation`.
- NDI® é marca registrada da Vizrt NDI AB: a linha está no "Sobre o 4clip". Como o runtime não vai
  no pacote, não há licença dele nos avisos de terceiros.
- Testes: `tests/fakendi/FakeNdiRuntime.cpp` vira duas bibliotecas de mentira (completa e
  "antiga", sem `NDIlib_send_send_audio_v3`), inspecionadas pelas funções `fourclip_fake_ndi_*`
  (`FakeNdiControl.h`, registros em `FakeNdiRecords.h`: último quadro, último bloco de áudio, nome
  do sender, envio de vídeo "parado" para encher a fila; fontes "na rede", receivers, quadros
  sintéticos entregues e devolvidos e o último tally); `tst_ndiruntime` cobre a ordem de busca e
  os estados, `tst_ndisendworker` a fila e a thread de envio, `tst_obsndi` (libobs) a saída inteira,
  `tst_ndireceive` a busca e a recepção sem a libobs e `tst_obsndiinput` (libobs) o input NDI.
  `tst_obsndireal` é o teste de verdade, manual (`FOURCLIP_NDI_REAL=1`; sem isso pula): com a libndi
  instalada, um receptor do próprio teste acha e recebe a saída do program (1080p UYVY, imagem e
  som do Master) e um sender de teste (barras e tom) entra num input NDI. O NDI do macOS anuncia
  `MÁQUINA.LOCAL (4clip N)`; a interface estima `MÁQUINA (4clip N)` e compara só o primeiro rótulo.
- Saída (send) e input (find/recv) são obrigatórios na tabela do `NdiLibrary`: um runtime sem
  algum deles fica `Incomplete` e nenhum dos dois é oferecido.

### Input NDI no motor

O motor recebe (abaixo); a tela está em "Input NDI no Adicionar input".

- Domínio: `NdiSource` (`src/core`) lê e grava `Input::settings` de `InputKind::Network` (o nome
  fica, gravado nos presets): `ndiName` (nome completo `MÁQUINA (fonte)`; vazio = nenhuma),
  `bandwidth` (`high`/`low`; ausente ou inválido = `high`), `receiveAudio` e `tally` (ausentes =
  ligados). `problem()` diz por que não abre (sem fonte escolhida).
- Contrato: `Engine::setNdiDiscovery(bool)` procura fontes enquanto ligado e
  `ndiSourcesChanged(QList<NdiSourceInfo>)` avisa a lista quando muda (e uma vez logo depois de
  ligar). `NdiSourceInfo` (nome e endereço) mora em `src/engine/NdiSourceInfo.h`, incluído pelo
  `Engine.h`, para o `src/ndi` não depender do motor. `SimulatedEngine` devolve duas fontes fixas;
  `FakeEngine` só registra as chamadas (`ndiDiscoveryCalls`).
- `src/ndi`: `NdiFinder` (RAII da busca, mostra as fontes deste computador), `NdiDiscovery` (cria
  o finder ao ligar, lê a cada segundo na thread do Qt, avisa só quando muda) e `NdiReceiver` (RAII
  da recepção, UYVY ou BGRA, progressivo, nome "4clip"; `capture` entrega a um `NdiFrameSink` e
  sempre devolve o quadro ao NDI; `setTally`). O receiver guarda uma **cópia** da tabela de
  funções: a libobs destrói a fonte numa thread própria.
- `src/obs`: `ObsNdiSource` registra o tipo `fourclip_ndi_source` (input, vídeo assíncrono e som,
  `type_data` = tabela do runtime) ao criar o `NdiRuntime`, antes da `ObsSourceFactory` listar os
  tipos. Cada fonte tem um `ObsNdiCapture`: thread própria chamando `capture(33 ms)` (cerca de um
  quadro: é também o máximo que a destruição espera, e recriar vários inputs NDI na troca de
  formato não segura a thread do Qt); sem vídeo por 1 s, a imagem é limpa
  (`obs_source_output_video2(nullptr)`) e aparece o fundo preto, como o Stream com
  `clear_on_media_end`, antes de o sinal virar `Lost` (3 s); vídeo UYVY
  (709 a partir de 720 linhas, 601 abaixo, faixa limitada) ou BGRA/BGRX (faixa cheia) por
  `obs_source_output_video2`, som planar em float (mono, estéreo, ou só os dois primeiros canais)
  por `obs_source_output_audio`, com a hora da chegada; fonte sem buffer. Ao destruir: para a
  thread, junta e só então solta o receiver.
- `ObsSourceFactory::networkLayers`: fundo preto + a fonte no enquadramento do input, com o
  `fourclip_signal_probe` (sinal Connecting/Live/Lost pelo mesmo caminho do Stream: `ObsStreamSignals`
  e `InputSignalWatch` não olham o tipo). Sem fonte escolhida ou sem o tipo registrado (runtime
  ausente, preset de outro computador): placeholder com o motivo. "Receber o áudio" desligado
  também cala a fonte no `ObsInputScenes` (como o Stream).
- Tally: só pelo que o motor já sabe. `setProgramSource` acende o program e `setPreviewSource` o
  preview (`ObsEngine::applyNdiTally`, também depois de criar ou refazer fontes); a fonte ignora se
  o input desligou o tally, e a thread de captura é quem chama o NDI. Overlays e camadas não
  acendem nesta etapa.
- Ordem em `ObsEngine::Parts`: logo abaixo do `ndiRuntime`, um dreno que espera a fila de
  destruição da libobs (`obs_wait_for_destroy_queue`) antes do `NDIlib_destroy`, e o
  `ndiDiscovery` (o finder sai antes do runtime).

### Input NDI no Adicionar input

- Trilho: o `InputCatalog` lista o NDI como os outros tipos; quem diz se ele dá para usar é o
  `InputsController` (conhece o motor): `kinds()` e a validação do rascunho perguntam ao
  `NdiInputAvailability::problem(Engine::ndiRuntime())`, que dá o motivo traduzido (instale ou
  atualize o NDI Tools; motor sem NDI). Preset de outro computador com input NDI: o painel mostra
  o motivo e não grava enquanto o runtime faltar.
- `NdiDiscoveryController` (`App.ndiSources`): conta quem está olhando. Cada `NdiForm.qml` chama
  `watch()` ao ficar visível e `unwatch()` ao sumir ou ser destruído; a procura liga com o
  primeiro e só desliga com o último (fechar o "Adicionar input" não esvazia a lista do painel de
  propriedades aberto). Abrir outro preset não mexe na procura: as fontes da rede não dependem
  do preset, e cada tela solta a sua. Sem runtime pronto, `watch()` não faz nada. `active` é só
  leitura. `searched` fica verdadeiro `SettleMs` (3 s) depois de ligar ou de `searchAgain()`: só
  então a lista vazia vira "Nenhuma fonte NDI encontrada" e a fonte escolhida ausente vira "fora
  da rede agora" (antes disso o NDI ainda está ouvindo a rede). A lista é esvaziada ao desligar.
- O nome deste computador para o NDI (`app/NdiMachineName`, lido do sistema na raiz de
  composição) entra pelo construtor no `NdiDiscoveryController` e no `ExternalOutputController`
  (que o passa ao `EngineOutputSync`): os dois usam o mesmo, e o `core/` não lê o sistema.
- `NdiSourceModel`: papéis `name`, `machine`, `sourceName`, `address`, `ownOutput`; fonte que
  sumiu sai, nova entra no fim, endereço novo avisa só esse papel (nunca reset). `ownOutput`
  marca `<este computador> (4clip N)` (`core/NdiSourceName` com o nome do `NdiMachineName`, a
  mesma estimativa do nome que a tela de Saídas mostra): escolher continua permitido, a linha só avisa "Saída deste 4clip".
- QML: `NdiForm` (sinal e "Reconectar" nas propriedades pelo `StreamSignalStatus`, lista,
  `NdiBandwidthChoice`, "Receber o áudio da fonte", "Enviar tally para a câmera" e o campo
  "Procurar também nestes IPs" desligado até a procura aceitar IPs extras), `NdiSourceList`
  (contagem, "Procurando…" até `searched` e depois "Nenhuma fonte NDI encontrada", "Procurar de
  novo", fonte escolhida fora da rede no topo só depois de `searched`) e `NdiSourceRow`. Diferenças
  do mockup `AddNetwork` (aba NDI): o NDI é o item "NDI" do trilho (o Stream é outro tipo), sem a
  coluna de formato (a procura não sabe a resolução sem conectar) e sem a faixa de rede na
  contagem.
- Rascunho: `InputDraft` valida pelo `NdiSource::problem` e o detalhe do cartão é
  `NDI · MÁQUINA (fonte)`; a prévia (`DraftPreview`) espera a fonte escolhida e mede o sinal como
  no Stream. Mudar "Receber o áudio" ou o tally recria a fonte (o receptor decide na criação);
  "Reconectar" refaz o input NDI como o do Stream.

### Saída NDI no ObsEngine

```
ExternalOutputController ─► EngineOutputSync ─► ObsEngine::startEngineOutput (ObsEngineNdi.cpp)
                                                   ▼
                                            ObsNdiOutputs (4 slots)
                                                   ▼ um por slot
   ObsNdiVideoFeed ──► ObsNdiOutput ◄── ObsNdiAudioFeed (Master do 4clip)
   (ObsRawVideoOutput)    │ NdiSendWorker (thread própria) ─► NdiSender ─► libndi
```

- `src/ndi` (no `fourclipui`, sem libobs): `NdiSender` (RAII de um sender), `NdiFrames.h` (quadro e
  bloco do lado do 4clip), `NdiBufferSlots` (estado dos buffers de uma fila) e `NdiSendWorker`. O
  worker tem a thread que chama o NDI; os callbacks da libobs só copiam para um de 3 quadros ou 32
  blocos de áudio pré-alocados e voltam. Sem buffer livre, descarta e conta (`droppedVideo`,
  `droppedAudio`), nunca espera. Envio síncrono (`send_video_v2`, `send_audio_v3`); o NDI não
  cronometra (`clock_video`/`clock_audio` desligados): o ritmo é o da libobs.
- `src/obs`: `ObsNdiVideoFeed` liga o vídeo, `ObsNdiAudioFeed` o Master (o `audio_t` do
  `ObsMasterBus`, mixagem 0, depois do limiter; toda saída NDI leva o Master, qualquer que seja a
  fonte), `ObsNdiOutput` é uma saída (sender + worker + feeds) e `ObsNdiOutputs` as quatro.
- Fonte do vídeo: program = mix principal (o mesmo do telão e da gravação) convertido pela libobs
  para UYVY (BT.709 limitado a partir de 720 linhas, BT.601 abaixo), opaco; preview e input =
  `obs_view` próprio com a cena no canal 0 e `obs_view_add2` em BGRA (sem conversão), saindo como
  BGRX (preview, opaco) ou BGRA com alfa (input: título, navegador e PNG sem fundo servem de key).
- Quadros crus por `ObsRawVideoOutput`: uma saída privada só de vídeo (`fourclip_raw_video`). Nesta
  libobs um `video_output_connect` solto não liga o mix (sem `raw_active` nada sai da GPU); a saída
  faz como a gravação (`obs_output_begin_data_capture`). Soltá-la (`obs_output_destroy`) espera o
  fim da captura: depois disso nenhum quadro chega.
- Timecode = timestamp da libobs / 100 (vídeo e áudio no mesmo relógio, o receptor alinha).
- Trocar a fonte no mesmo slot mantém o sender (mesmo nome na rede); input → outro input ou o
  preview que mudou (`setPreviewSource` → `retargetPreview`) só troca a cena do view.
- Formato novo (`ObsEngine::resetVideo`): `suspend` solta os vídeos (saídas cruas e views), o
  `obs_reset_video` roda e `resume` refaz no formato que ficou valendo, com os mesmos senders (o
  receptor vê um corte curto). Com uma trava ligada (gravação, transmissão, MultiCorder) nada solta.
- Os views seguram cenas: entram no `ObsSourcesRebuild` (`releaseScenes`/`restoreScenes`) e, ao
  apagar um input, `dropInput` para as saídas dele (confirmam `false`). Um input numa saída NDI
  conta como mostrado (`ObsShownInputs`, pelo `refreshShown`).
- Ordem em `ObsEngine::Parts`: `ndi` antes de `iso` (sai antes das cenas e do Master) e o
  `ndiRuntime` logo abaixo do runtime da libobs (o `NDIlib_destroy` vem depois de todos os senders).
- Confirmações (`engineOutputStateChanged`) e falhas (`errorOccurred`, "A saída N em NDI não
  iniciou: motivo") vão pela fila do Qt, como no `SimulatedEngine`.
- O botão Tela cheia do rodapé (`App.output.fullscreenOutput`) e a primeira saída que leva o
  program a um monitor ou janela são o mesmo interruptor (ligados no `AppController`; regra em
  `ProgramScreenOutput`). Ele nunca liga NDI, SDI ou câmera virtual: sem saída assim, ajusta
  uma saída desligada para program no segundo monitor automático (ou não faz nada, com as
  quatro em uso). O selo NO TELÃO e a legenda do botão seguem o que está de fato na tela
  (`screenOutputShowing`, `screenOutputStatus`), não só o pedido.
- Input apagado ou que o preset cita e não abriu: a saída e o quadro do multiview que o
  mostravam ficam pretos de vez (o `InputModel` reaproveita ids).
- Medidores de áudio por quadro do multiview (opção "Medidores de áudio"): duas barras L/R
  (`AudioMeter.qml`, o mesmo do mixer) coladas à direita do quadro, ao lado do vídeo nativo
  (nunca por cima). Program sempre; Input e Preview só quando o tipo do input pode ter som
  (`InputKind::hasAudio`). O PGM mostra o maior entre o Master e o input no ar (o Master ainda
  não leva o som dos inputs; overlays não entram). Input mudo: o medidor esmaece, mas mede.
  Enquanto a opção está ligada o motor mede, mesmo com o multiview fechado.

## Programação

A `Rundown` fica no `Project` (preset): itens que apontam para inputs, blocos de itens
consecutivos com nome e "avançar sozinho", hora de início. As regras de edição (agrupar,
desagrupar, mover, soltar sobre outro item) estão em `RundownEditor` (domínio, testado);
`RundownPlayback` segue o program e o preview do switcher para marcar NO AR / PREVIEW e
manda o próximo item ao ar quando a mídia do atual termina. Itens de inputs apagados saem
sozinhos; abrir outro preset zera as marcas.

Hora marcada do bloco (`RundownBlock::fixedMinute`, `"fixedMinute"` no preset só quando existe;
o relógio no cabeçalho do bloco): no roteiro o bloco começa nessa hora, mesmo que o anterior
acabe antes ou depois (`RundownTimeline::plan`, domínio); se o que vem antes passa da hora
marcada, o horário do bloco fica amarelo (`blockLate`). Ao chegar a hora, o `RundownSchedule`
(timer de 1 s com relógio injetável) avisa e o `RundownController` leva o primeiro item do
bloco ao ar, a não ser que o item no ar já seja do bloco ou de depois dele. Só a passagem pela
hora conta: abrir o preset depois da hora ou um salto do relógio de mais de 10 s não dispara.
Partir um bloco ao meio deixa a hora marcada só no pedaço da frente. Testes:
`tst_rundownschedule`.

Edição de item e de bloco: o lápis do cartão (ou o botão direito) abre `RundownItemEditor`; o
lápis do cabeçalho do bloco abre `RundownBlockEditor`. Os dois leem e gravam por
`App.rundown.details` (`RundownDetails`, que valida o texto e chama o `RundownEditor`); cada
campo grava ao sair dele. Nenhum ajuste mexe no ar: vale quando o item for ao ar.

- **Hora de fim do bloco** (`RundownBlock::endMinute`, `"endMinute"`): no roteiro, o que vem
  depois do bloco começa nessa hora; se os itens do bloco passam dela, o horário fica amarelo
  (`blockOverrun`). Na hora, **se o bloco está no ar**, o item depois do bloco vai ao ar
  (`RundownSchedule::endDue`); com o operador fora do bloco, ou sem item depois, nada acontece.
- **Hora marcada do item** (`RundownItem::fixedMinute`): como a do bloco, mas para um item; vence
  a do bloco quando os dois marcam o primeiro item. Atraso: `late` no cartão (relógio amarelo).
- **Tempo no ar** (`RundownItem::airLimitMs`, opcional; 0 = fica até o operador trocar): vira a
  duração do item no roteiro (vence a da mídia). O `RundownAirTimer` começa a contar quando o
  item vai ao ar de verdade (fim da transição); **quando o tempo acaba e o item continua no ar,
  o próximo item da programação vai ao ar** (como o "Próximo"). Último item: fica no ar. O
  operador trocar antes cancela a contagem.
- **Overlays do item** (`RundownItem::overlays`, um input por canal OV1–OV3, `"overlays"` só
  quando há algum): o `RundownOverlayCues` liga os overlays do item quando ele vai ao ar e, quando
  sai, desliga os que ele ligou e ainda estão no canal, menos os que o item seguinte também quer
  (não pisca). Canais que o item não usa ficam como o operador deixou; overlay trocado à mão não
  é desligado. Input apagado sai dos overlays dos itens.

Overlays e tempo no ar só seguem o ar de verdade: as marcas que mudam por edição ou por abrir um
preset (`RundownController::commit`) só são anotadas (`adopt`), sem ligar overlay nem contar.

Arrastar: soltar um item no meio de outro do mesmo bloco troca os dois de lado (antes isso não
fazia nada); o bloco inteiro se arrasta pela alça do cabeçalho (`RundownEditor::moveBlock`), só
para entre blocos e itens soltos (destino no meio de outro bloco vai para antes dele). Testes:
`tst_rundownitemsettings`.

Item com pedido de plugin (`RundownCue`: ação, parâmetros, chave e rótulo; ex.: hino 15 da
fila do Hinário): as ofertas vêm da interface `RundownCues` (no app, `PluginRundownCues`, pela
consulta `InputType::rundownCuesQuery` do plugin dono do input) e entram pelo "+ Adicionar".
As ofertas e o "+ Adicionar" ficam em `RundownCueOffers`.
O pedido roda **só ao levar o item ao ar** (`RundownPlayback::take`, antes do Quick Play),
nunca no preview: a apresentação do plugin é compartilhada e o telão por saída externa (que o
switcher não conta como "no ar") mostraria a troca sem o operador cortar. Recusado (plugin
inativo, conteúdo fora deste computador, input de outro plugin), o item não vai ao ar e
`RundownController::problem` mostra o aviso no painel até o próximo item que entrar certo (ou até fechar o aviso);
o `RundownProblem` guarda o item recusado e traduz na leitura (trocar o idioma troca o aviso aberto). Item cujo
input já está no program (dois hinos seguidos no mesmo input Hinário): só o pedido roda e o item vira o no ar, sem
preview nem transição do input para ele mesmo (o preview montado fica). O
pedido fica no preset (`"cue"` no item, só quando existe) com o rótulo, para o cartão mostrar
"Hino 15 · Castelo forte" mesmo com o plugin desligado; tirar o conteúdo da fila do plugin não
tira o item. Testes: `tst_rundowncueitems`, `tst_projectserializer`, `tst_pluginregistry`.

## Playlist do rodapé

A `Playlist` fica no `Project` (`playlist` no `.4clip`): itens `{input, durationMs, auto}` (1 s a
1 h, 10 s por padrão; `auto` = fica o tempo do vídeo, `PlaylistEntry::effectiveDurationMs`, e sem
a duração do arquivo vale `durationMs`), a transição entre eles (nome de um botão de transição,
`Cut` ou vazio para o Quick Play) e "Repetir". O `PlaylistController` toca: o tempo de cada item
conta desde o começo da transição dele (`PlaylistClock`, que pausa sem perder o que falta); item
cujo input já está no program só conta o tempo; se o operador está no meio de uma transição na
hora da troca, a Playlist espera ela acabar; input apagado sai da lista e a lista vazia para.
Tirar da lista o item que está no ar deixa `currentIndex` em -1 (nenhum cartão aceso) e, no fim
do tempo, entra o que vinha depois dele; o último item tirado volta com `restoreRemoved`.

Segurança (desde a 0.2.4, ao contrário do vMix): quando o program passa a ser um input que a
Playlist não levou ao ar (corte, take da Programação, atalho, API, a transição do operador que ela
esperava), ela **pausa** (`pausedByCut`) em vez de tirar do ar o que o operador escolheu no fim
do tempo. Retomar leva ao ar o próximo item. O preview nunca pausa. Pausar à mão congela o tempo
do item no ar e Retomar continua de onde parou.

A tela é uma faixa fixa acima do rodapé (`PlaylistDock.qml`), que nunca fecha sozinha: comando à
esquerda (`PlaylistDockControls`) e os itens em cartões com miniatura (`PlaylistDockTrack`,
`PlaylistDockCard`), com NO AR (contagem e barra), PRÓXIMO, PAUSADA, PRIMEIRO e ÚLTIMO. Inputs
entram arrastados da grade (as mesmas chaves `fourclip/input/<id>` das abas) ou pelo alvo "+
Adicionar" no fim; os cartões se reordenam arrastando (`fourclip/playlist-row/<posição>`). O
tempo sai de um menu com tempos prontos, Auto para vídeo e "Outro…" (`PlaylistItemMenu`). O modo
da faixa (`hidden`, `open`, `compact`) fica no preset (`WorkspaceLayout::playlistDock`); sem
altura para ela aberta sem tirar o mínimo da grade, ela fica compacta sozinha (uma linha com os
controles e o que está no ar). O botão Playlist do rodapé só mostra ou esconde a faixa (nunca
põe nada no ar); tocando, mostra o item no ar e o tempo, com Parar/Retomar colado. Protótipo da
faixa: artefato "4clip — Playlist nova".

## Slides do PowerPoint e do Keynote

O input Slides abre PDF e também apresentações (.pptx, .ppt, .key, .odp, lista em
`core/SlideFiles`): elas são convertidas neste computador uma vez e daí abrem pelo `SlideDeck`,
como imagens das páginas.

- **Conversores** (`src/platform`, porta `SlideConverter`): `makeSystemSlideConverters()` devolve
  a cadeia do sistema, tentada em ordem até um dar certo. Cada um grava um PDF
  (`Output::Pdf`) ou já as imagens dos slides (`Output::Images`). macOS: Keynote e PowerPoint por
  AppleScript (`AppleScriptSlideConverter`, `osascript`, PDF; o Info.plist tem
  `NSAppleEventsUsageDescription`), depois LibreOffice. Windows: PowerPoint por COM num script do
  PowerShell (`WindowsPowerPointSlideConverter`): abre sem janela e grava cada slide visível como
  PNG no tamanho do quadro (`Slide.Export`), avisando slide a slide; sem PDF em qualidade de
  impressão no meio, que era a maior parte da espera. Se falhar, o PowerPoint de novo pelo PDF
  (`ppSaveAsPDF`, o caminho antigo, de reserva), depois o LibreOffice. Linux: LibreOffice
  (`LibreOfficeSlideConverter`, `soffice --headless --convert-to pdf` com perfil temporário).
  Cada programa roda por `ConversionProcess`: a entrada padrão fecha ao abrir (o PowerShell com a
  entrada redirecionada e aberta pode ficar esperando por ela em vez de terminar), linhas `progress <feitos> <total>` na saída
  padrão viram andamento, e o processo morre no cancelamento ou depois de 3 min sem sinal de vida
  (sem terminar nem avisar andamento).
- **Cache** (`media/SlideCache`): a conversão fica no cache do app (sobrevive a fechar o preset e
  o 4clip), com a chave tirada do caminho, do tamanho e da data de modificação do original:
  `<cache do app>/slides-pdf/<sha1>.pdf` ou `<cache do app>/slides-images/<sha1>/page-001.png…`
  (`media/SlidePageFolder`). Original alterado = chave nova = conversão de novo. O PDF é gravado num
  `.part.pdf` e só renomeado no fim; a pasta de imagens só vale com o marcador `pages.txt`, gravado
  por último. Nada pela metade parece pronto. O preset guarda o caminho do original.
- **Conversão** (`media/SlideConversion`, na thread do `SlideConversionRunner`): tenta os
  conversores; com PDF, desenha as páginas no tamanho do quadro ali mesmo (`SlideDeck::renderPages`
  com andamento), para o `Engine::updateInput` que vem depois achar tudo no cache e não travar a
  interface. Imagens do programa saem pelo menos em Full HD e não são refeitas quando o quadro
  muda (a fonte as ajusta). As páginas são gravadas com `QSaveFile`: a thread da conversão e a da
  interface podem pedir a mesma página sem ler uma imagem pela metade.
- **Regras** (`SlideConversionController`, `App.slideConversion`): converte o arquivo que o
  formulário acompanha (`watch`; no "Adicionar input", logo ao escolher o arquivo) e os inputs de
  Slides do projeto que apontam para uma apresentação sem conversão em dia (preset aberto, input
  adicionado, arquivo trocado). Uma conversão por vez, em fila, numa thread própria
  (`SlideConversionRunner`); o tamanho do quadro vem do `App` (`Parts::pageSize`). Andamento do
  arquivo acompanhado em `slidesDone`/`slidesTotal`. Ao terminar, a fonte de cada input com o
  arquivo é recriada (`Engine::updateInput`) e sai `converted(file)`; até ali o `SlideDeck` trata
  a apresentação como arquivo vazio, sem erro. Falha fica guardada por arquivo até o próximo preset
  aberto ou o "Tentar de novo"; cancelar não conta como falha. Sem nenhum conversor, a mensagem
  sugere instalar o LibreOffice ou exportar PDF. O log diz o programa e quanto tempo levou.
- **QML**: `SlidesForm` aceita as extensões novas no seletor e mostra `SlideConversionStatus`
  ("Convertendo com o PowerPoint: 12 de 40 slides" com barra de progresso quando o programa conta,
  senão progresso indeterminado; "Cancelar conversão"; ou o erro com "Tentar de novo").
- Animações e transições do arquivo não passam: cada slide vira uma imagem parada. Slides ocultos
  ficam de fora no PowerPoint do Windows, como na apresentação de slides.

## Arrastar arquivos para a grade

Como no vMix, soltar um ou vários arquivos do Finder (ou do Explorer) sobre a grade de inputs
cria um input por arquivo. A regra é do `DroppedFiles` (domínio) e do `FileDropController`
(`App.fileDrop`); o QML (`FileDropArea`, dentro do `InputGrid`) só passa as URLs e o ponto.

- Tipo pela extensão, as mesmas do "Adicionar input" (`MediaItem`): imagem → Imagem; vídeo ou
  áudio → Vídeo e áudio; PDF ou apresentação (.pptx, .ppt, .key, .odp; `SlideFiles`) → Slides.
  Lista, Título, Câmera etc. não vêm de um arquivo solto.
- Cada input nasce do `InputsController::newDraft` do tipo (padrões de áudio de inputs novos,
  repetir desligado), com o caminho em `settings.file`, o nome do arquivo sem extensão como nome
  e o nome completo no detalhe ("Vídeo · Abertura.mp4"), e passa pelo mesmo `add` (validação).
- Ordem do arraste; entram na aba do operador aberta (`App.currentUserGroup`; numa aba
  inteligente ou em Todos, sem aba). Soltar entre cartões põe o grupo ali, pelos mesmos passos
  do `InputSelection::reorderSteps` do arraste de cartões; soltar depois do último, no fim.
- Pasta: entram os arquivos aceitos de dentro dela (só o primeiro nível), em ordem de nome com
  números ("2.jpg" antes de "10.jpg"); os outros arquivos, subpastas e ocultos ficam de fora sem
  aviso. Pasta sem nenhum arquivo aceito fica de fora pelo nome.
- O que ficou de fora (tipo que o 4clip não abre, link de site, PDF que não abriu) sai na faixa de
  aviso (`FileDropController::notice` → `App.notice`), pelo nome.
- Durante o arraste, a grade ganha borda de destaque, a linha de onde caem e "Soltar 3 arquivos"
  (com "1 fica de fora" quando for o caso), pela contagem do `FileDropController::preview`.
- Só a grade aceita arquivos: soltar nos monitores, na Programação ou na Playlist não faz nada
  (ali o soltar teria outro sentido, como trocar a fonte de um input).

## Abas inteligentes

Com o interruptor de Configurações › Abas ligado (`smartTabs` no `.4clip`), o `SmartTabModel`
mostra uma aba por categoria de `SmartTabs` que tem algum input, depois das abas do operador:
Câmeras (câmera, tela, NDI, Stream), Mídia (vídeo, imagem, lista) e Igreja (slides, título,
navegador e plugins). A chave `smart:<categoria>` filtra a grade pelo tipo (`InputFilterModel`)
e nunca vai para `Input::groups`: input novo e "Gerenciar abas" usam `App.currentUserGroup`
(vazio numa aba inteligente), elas não recebem cartões soltos e a grade volta para "Todos" se a
aba aberta some (`CurrentTabController`, dono da aba aberta; o `AppController` só repassa). Tipo de input novo: escolher a categoria em `SmartTabs::categoryOf`.

## Conta-gotas do chroma key

Com o chroma ligado, a miniatura já não tem o verde. Por isso o conta-gotas pede ao motor um
quadro cru (`Engine::requestInputFrame` → `inputFrameReady`, uma resposta por pedido): na libobs,
`ObsInputFrame` copia os itens da cena conteúdo (mesmas fontes, posição e recorte) numa cena
privada temporária sem os filtros da aba Imagem, desenha uma vez fora da tela (960×540) e lê na
hora; o simulado devolve um fundo verde com uma silhueta. O `ColorPickerController` guarda o
quadro, ignora respostas velhas e devolve a média 5×5 em volta do clique (`FrameColor`); a
`ImageTab` aplica a cor no rascunho, como se fosse digitada. A tela é o `ChromaKeyPicker.qml`
(quadro parado em `FrameView`).

## Monitores com painel aberto (miniatura grande)

As telas nativas do preview e do program (`VideoSurface`) ficam por cima de tudo o que o QML
desenha; com algo aberto por cima elas se suspendem e a `ThumbnailView` ocupa o monitor. Quem
suspende: diálogo modal que escurece a janela (`dim`), o véu do tour e os menus da barra
(`ModalState.videoSuspended`, todos os monitores) e, para os outros popups (menus do cartão,
popovers de áudio, listas do `TComboBox`, o painel de propriedades), só o monitor que o retângulo
do popup cruza (`ModalState.popupRects` → `VideoSurface.popupRects`; o `ModalTracker` manda o
retângulo do fundo do popup, já na janela, ao abrir e quando ele se move). Antes, qualquer popup
derrubava os dois monitores, e as miniaturas grandes no lugar deles pesavam no notebook; o painel
de propriedades, na direita, agora só suspende o program (teste `tst_videosurface`). Essa miniatura tinha 320×180 fixos: ampliada no monitor, a letra
do Hinário (e qualquer imagem) ficava borrada enquanto as Propriedades estavam abertas, e um projeto
de outra proporção saía deformado. Agora o tamanho vem de `ThumbnailSizes` (engine, puro, teste
`tst_thumbnailsizes`): preview e program com lado maior de 1280 px, cartões com 320, a prévia do
"Adicionar input" com 640 fixos (`DraftSide`), todos na proporção do projeto (`ObsThumbnails::setCanvas` refaz as texturas quando o formato muda). As
miniaturas dos monitores só são desenhadas enquanto aparecem (o `ThumbnailView` assina a chave só
visível), então o custo maior fica restrito a quando há um painel aberto. Cada `ThumbnailView`
reaproveita a sua textura de GPU (`ThumbnailTexture`, um `QSGTexture` com o `QRhi` do Qt, por isso
o `Qt6::GuiPrivate`): o mesmo tamanho só recebe os pixels novos; antes, cada quadro (30 por segundo
por monitor coberto) criava e soltava uma textura (`createTextureFromImage`). Teste
`tst_thumbnailtexture` (QRhi sem placa).

Custo em máquina fraca (primeiro teste no Windows, i5 de 6ª geração com GPU integrada): cada
miniatura é a cena do input desenhada de novo, com o contexto gráfico da libobs preso. A captura
roda na thread de vídeo (`obs_queue_task` de gráfico); a interface só recebe a imagem pronta, porque
esperar o Present do Direct3D na thread do Qt trava o Windows. Como `obs_reset_video` joga fora a fila de
tarefas de vídeo, `ObsEngine::finishPendingThumbnails` espera a captura pendente antes de refazer o
vídeo e ao sair (teste `tst_obsvideo`). Por isso: os cartões andam a 5 por
segundo; `ThumbnailRotation` (engine, puro,
teste `tst_thumbnailrotation`) deixa no máximo 6 cartões por ciclo, revezando os outros. Program,
preview e rascunho só são pedidos quando a miniatura faz o papel do vídeo (diálogo aberto por cima
do monitor) e aí andam a ~30 por segundo, com os cartões ainda a 5: a 5, o program parecia travado; cada quadro lido sai da GPU uma vez só; e o lado da miniatura
segue a densidade da tela (`ThumbnailSizes::forKey(..., pixelRatio)`): numa tela comum, cartão de
192 px e monitor de 640. Os medidores dos canais do mixer seguem a mesma ideia: o callback da
libobs só grava atomics e `ObsAudioMixer::publishLevels` entrega um lote a cada 50 ms. O mesmo
vale para o nível de cada input (`InputMeterFeed`): nível repetido, inclusive o silêncio, não
acorda a grade.

As views entram e saem em rajadas: trocar de aba recria todos os cartões, e um cartão que muda de
cena sai e volta na mesma chave. Cada `setThumbnailKeys` entra no contexto gráfico da libobs e
recria texturas, com a thread de vídeo esperando. Por isso o `ThumbnailHost` junta as mudanças das
views num pedido só, na volta do laço de eventos, e não pede nada quando as chaves não mudaram
(teste `tst_thumbnailhost`); os pedidos de fora (snapshots da API) saem na hora. Com a libobs, o
`VideoView` do cartão (o desenho do motor simulado) nem é criado.

## Janela principal em telas pequenas

Um notebook de 1366 × 768 com a barra de tarefas do Windows deixa ~460 px entre o topo e o
rodapé. Antes, a coluna das transições (~330 px) e os 200 px mínimos da grade passavam disso: a
divisão não andava e os cartões ficavam cortados, com os botões fora da vista. Agora:
`MonitorsArea` fica compacta abaixo de 400 px (menos margem, monitores sem a legenda, coluna das
transições com botões e T-bar mais baixos); a grade (`InputGrid`) encolhe a miniatura até caber na
altura visível (mínimo `Theme.inputCardMinThumb`, o vídeo ganha faixas dos lados) e esconde a linha
do detalhe, então os botões do cartão ficam sempre à vista; o mínimo da grade na divisão é uma
fileira desses cartões compactos; e o automático (`WorkspaceLayout::AutoMinGridPixels`, 200 px)
dá o resto aos monitores. A janela aceita até 620 px de altura.

## Ritmo do vídeo no Windows

No Windows 11, um app coberto ou minimizado (o PowerPoint maximizado por cima, por exemplo) entra no
modo de eficiência e perde a resolução de 1 ms do timer: a libobs dorme em degraus de 15,6 ms e o
vídeo atrasa quadros. `ProcessPriority` (platform; Windows com `SetProcessInformation`, nos outros
sistemas não faz nada) desliga essa economia ao iniciar, e a thread de vídeo da libobs sobe para
acima do normal a cada `obs_reset_video` (`ObsRuntime::resetVideo`). Para medir no computador da
igreja: `ObsFrameDropLog` (obs) escreve no log, a cada segundo com perda, os quadros atrasados no
render e os pulados na saída; `UiStallWatch` (app, com `StallTally` em core, teste
`tst_stalltally`) escreve as travadas da thread da interface acima de 100 ms. Com a hora do log dá
para cruzar com o que o operador fazia.

O que tirava trabalho da thread de vídeo e da interface (segunda rodada):

- **Estrofe, versículo, página e item sem PNG** (ver "Imagens paradas sem PNG"): nada é lido de
  arquivo dentro do tick de vídeo.
- **FTB no tick de vídeo** (`ObsBlackFade` com o `BlackFade` de engine, testes `tst_blackfade` e
  `tst_obsfadetoblack`): o preto do FTB é uma fonte da libobs no canal do FTB que anda o fade de
  500 ms (InOutQuad) pelo relógio do vídeo. Antes, um `QVariantAnimation` da thread do Qt trocava a
  cor de um `color_source`: com a interface travada no meio, a transmissão ficava parada num cinza.
  Apertar FTB no meio volta do nível atual, como antes.
- **Log sem esperar o disco** (ver "Log em arquivo e quedas").
- **Popups que não cobrem os monitores não os suspendem** e a miniatura reaproveita a textura (ver
  "Monitores com painel aberto").

Os menus da barra do Windows e do Linux (`AppMenuBar`) também caem por cima dos monitores:
`ModalState.menusOpen` suspende o vídeo nativo sem contar como diálogo, para Configurações e
Atalhos continuarem valendo dentro do menu aberto.

## Imagens paradas sem PNG (`ObsFrameSource`)

No Windows o build não tem obs-browser: cada estrofe do Meu Hinário e cada versículo da Bíblia
era desenhado em QPainter, codificado em PNG e gravado no disco na thread da interface, e o
`image_source` da libobs lia o PNG dentro do tick de vídeo (o `obs_source_update` de uma fonte de
vídeo é adiado para lá). O mesmo valia para cada página de Slides e imagem de Lista. No notebook,
cada troca atrasava quadros. Agora:

- `ObsFrameSource` (obs) é uma fonte de vídeo própria que mostra a imagem de um `StillFrame`
  (media, sem libobs, teste `tst_stillframe`). A imagem chega pronta (ARGB32 premultiplicado, que
  é BGRA na memória) e o tick só a sobe para a GPU, na mesma textura enquanto o tamanho não muda;
  o desenho copia o do `image_source` (alfa premultiplicado, sRGB), para a imagem sair igual. Não é
  uma fonte assíncrona (`obs_source_output_video`): a libobs descarta no tick seguinte o quadro que
  chega com a fonte fora de tela, e o input fora do ar perderia a troca (teste
  `tst_obsstillframes`, `imageThatArrivesOffScreenIsShownLater`).
- `StillFrame` recebe um quadro em memória (`show`) ou lê um arquivo num pool de duas threads
  (`load`, `ImageDecode`: orientação do EXIF, encolhe o que passa de `bounds`), com os próximos já
  lidos (`upcoming`); o pedido mais novo vence e o cache fica só com o pedido e os próximos.
- **Plugins**: o `plugincommon::SlideOutput` desenha a tela numa thread própria
  (`FrameRenderQueue`: um desenho por vez, pedido novo do mesmo input substitui o que espera,
  entrega na ordem na thread do Qt) e manda a imagem por `PluginHost::setInputFrameImage`. Sem
  `acceptsFrameImages` (motor simulado), o PNG de antes. O fundo sem preto (`BlackAsAlpha`, gravado
  com `QSaveFile`) também é preparado na thread do desenho. Quadro em arquivo (plugin em outro
  processo) é lido em segundo plano pela mesma fonte.
- **Lista e Slides** (`ObsSequencePlayer`): as imagens paradas vão por uma `ObsFrameSource` com
  `bounds` do tamanho do quadro, com a próxima e a anterior da ordem de reprodução já lidas
  (`SequenceCursor::itemAt`). Imagem que ainda não chegou deixa a anterior na tela (vindo de um
  vídeo, fica vazio em vez de mostrar uma imagem velha); a fonte refeita com o input no ar ou no
  preview lê a primeira imagem na hora, para não piscar vazia. GIF continua no `image_source`
  (animado).
- Ficou como estava: o input Imagem e a prévia do "Adicionar input" de plugin (`DraftPreview`)
  usam o `image_source`, que lê o arquivo ao criar a fonte (na thread da interface, uma vez), não
  no tick de vídeo.

## Log em arquivo e quedas

No Windows o 4clip é um app de janela: o stderr não vai para lugar nenhum. `LogFile` (app, teste
`tst_logfile`) recebe as mensagens do Qt (`qInstallMessageHandler`, sem tirar o tratador de antes)
e grava em `LogFolder::path()` (`<dados>/logs`; no Windows `%APPDATA%\4clip\4clip\logs`), uma
linha por mensagem, de qualquer nível; as 5 últimas sessões ficam (`4clip.log`, `4clip.1.log`...).
Quem loga (a interface, as threads de vídeo e áudio da libobs) só formata a linha e a põe numa
fila; uma thread do `LogFile` grava e descarrega cada lote logo em seguida. Antes, cada linha era
gravada e descarregada sob uma trava na thread de quem logava. Numa mensagem fatal a fila inteira
vai ao arquivo (`flush`, na thread que caiu) antes do minidump; numa exceção não tratada, o
`CrashDump` grava o minidump e depois o resto da fila (`LogFile::flushInstalledAfterCrash`, com
travas de espera curta).
As mensagens informativas da libobs (CPU, GPU, memória, formatos) vão para `fourclip.libobs`.
`CrashDump` (platform; só Windows, com dbghelp) grava `4clip-crash-<data>.dmp` na mesma pasta numa
exceção não tratada e numa mensagem fatal: o erro fatal da libobs (`base_set_crash_handler`, que
por padrão chama `exit(0)` e fazia o 4clip sumir sem rastro) vira `qCFatal`, e o `LogFile` chama o
minidump depois de gravar a linha. Ajuda › Abrir pasta de logs (`AppMenu.openLogsFolder`).

## Luma key (fundo preto)

Letra clara sobre fundo **preto** (comum nas configurações do Meu Hinário) não sai com o chroma
key: o chroma recorta por matiz, e preto, cinza e branco não têm matiz, então a chave no preto
levaria junto a letra branca ou não tiraria nada. Para isso a aba Imagem tem o **luma key**
(`ImageAdjust::luma`, cartão `LumaKeyCard.qml`), que recorta por brilho, como o "Luma Key" do vMix:
o que fica abaixo do limite (`threshold`, 12% por padrão) some, e a suavização (`smoothness`) deixa
semitransparente a faixa logo acima, para a borda e a sombra da letra não serrilharem. Na libobs é
o `luma_key_filter_v2` (`luma_min`/`luma_min_smooth`; `luma_max` = 1, o branco fica), entre o chroma
e a correção de cor (`ObsImageFilters`). Vale para qualquer input (vídeo de letra sobre preto,
logotipo com fundo preto). Arte que **esmaece** até o preto não sai bem com ele (qualquer limiar
corta o degradê): para o Hinário a saída é o "Fundo transparente" do próprio input, que converte o
preto em alfa sem limiar (`plugincommon::BlackAsAlpha`, ver docs/plugins/MEU-HINARIO.md).

## Testar conexão e velocidade da transmissão

"Testar conexão" (`StreamConnectionTest`, um `RtmpProbe` por destino) conecta ao servidor do
destino (TLS no `rtmps://`) e faz só o aperto de mão do RTMP (C0+C1 → S0+S1, e o C2 de volta),
sem `connect` nem `publish`: nada vai ao ar e a chave não sai do cofre. O cartão mostra o tempo de
resposta ou o motivo (servidor não encontrado, recusou, TLS, não é RTMP, sem resposta em 8 s).
Mudar o servidor apaga o resultado. "Testar velocidade" continua desligado de propósito: medir
upload de verdade exige mandar vídeo a quem aceite e conte os bytes, e o RTMP do YouTube e do
Facebook só aceita publicando com a chave (o evento iria ao ar); o aperto de mão tem poucos bytes
para medir banda. A taxa real aparece na saúde da transmissão assim que ela começa.

## Configurações gerais (deste computador)

Configurações › Geral guarda no QSettings do computador o que não é do projeto:

- Idioma: `LanguageController` (só os idiomas que têm tradução embutida). Texto traduzido fora
  de uma classe com `Q_OBJECT` (funções livres em `namespace fourclip::X`, structs simples) usa um
  `struct Text { Q_DECLARE_TR_FUNCTIONS(X) };` local e chama `Text::tr(...)`: o contexto fica
  igual no lupdate e ao rodar. Nunca um `tr()` livre que chama `QCoreApplication::translate`,
  porque o lupdate grava `fourclip::X` e o programa procura `X` (o inglês não aparece).
  `tst_translationcontexts` carrega o `i18n/fourclip_en.ts` de verdade e confere; também varre
  `src/` e `plugins/` atrás de `tr()` livre. O `lrelease` roda com `-nounfinished`: a sugestão
  que o lupdate copia de texto igual em outra tela fica no .ts para revisar, mas não vai ao ar.
- Tema: Escuro, Claro ou Do sistema, em `ThemePreference` (dentro do `AppPreferencesController`,
  `App.preferences.theme`; chave `preferences/theme`, gravada por nome). `light` diz qual paleta
  vale agora; no "Do sistema" ela segue a porta `SystemColorScheme` (src/platform; no app lê o
  `QStyleHints`, nos testes o `StubColorScheme`) e muda junto com o macOS. A mesma porta põe a
  moldura da janela e os diálogos nativos no tema escolhido. O `Theme.qml` aponta para `DarkPalette`
  ou `LightPalette` (tipo `ThemePalette`, os mesmos tokens) e troca ao vivo; áreas de vídeo usam tokens fixos
  (`video*`), escuros nos dois temas. Detalhes e contrastes no design/STYLE.md.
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
  asserção `kIOPMAssertionTypePreventUserIdleDisplaySleep` ("4clip aberto: evita o repouso") enquanto o 4clip estiver
  aberto e a opção ligada; a de tela porque o operador e o telão precisam da imagem (ela também
  impede o repouso do sistema). Nas outras plataformas, `NullSleepInhibitor`.
- Verificar atualizações: `UpdateController` (`App.updates`), que também mora em Configurações ›
  Sobre (versão, "Procurar atualizações…"). Detalhes abaixo, em "Atualizações do 4clip".

## Nome antigo (Airo) e migração

Até a 0.1.2 o app se chamava **Airo**. Na 0.2.0 virou **4clip** (domínio 4clip.io). Nos textos o
nome é "4clip"; nos identificadores, que não podem começar com dígito, é `fourclip` (namespace C++,
alvos do CMake, variáveis `FOURCLIP_*`, módulos QML `FourclipUi`, esquema de link `fourclip://`,
serviço `_fourclip._tcp`, ids `io.fourclip.*`, incluindo o bundle id `io.fourclip.studio`: os ids
de app do freedesktop e do D-Bus não aceitam parte começando por dígito). Arquivos: presets `.4clip`,
pacotes de plugin `.4clipplugin`, pacotes `4clip-<sistema>`.

O que a 0.1.x gravou continua valendo, sem pedir nada ao operador:

- **Presets `.airo`:** abrem pelo "Abrir preset" (o filtro aceita `.4clip` e `.airo`) e pelos
  recentes. A versão do formato era a chave `"airo"`; `ProjectSerializer::formatVersion` lê
  `"4clip"` ou `"airo"`, e o arquivo salvo de novo leva `"4clip"`.
- **Configurações e dados:** `LegacyAiroData::migrate()` (em `src/app`, chamado no `main` antes de
  qualquer leitura) copia o QSettings "Airo"/"Airo" quando o do 4clip está vazio e a pasta de
  dados `<base>/Airo/Airo` quando `<base>/4clip/4clip` ainda não existe. O antigo fica intacto.
- **Pasta de presets:** se existe `Documentos/Airo` e ainda não existe `Documentos/4clip`, os
  presets continuam sendo salvos na pasta antiga (`PresetFiles::defaultFolder`).
- **Cofre:** `MigratingSecretStore` lê do serviço "4clip" e, quando falta, do "Airo", copiando
  para o novo. Apagar tira dos dois.

Testes: `tst_legacyairo`.

## Atualizações do 4clip

Detalhes, formato do feed e a chave de assinatura em [ATUALIZACOES.md](ATUALIZACOES.md).

- `src/update/` não conhece QML nem o motor: `UpdateCheck` baixa o `4clip-update.json` e o `.sig`,
  confere a assinatura Ed25519 (`UpdateFeedSignature`, com as chaves de `UpdateKeys.cpp`) e só
  então lê o feed (`UpdateFeed`). `UpdateDownload` baixa o pacote para `<nome>.part` e só o
  entrega se tamanho e SHA-256 conferem. Rede pela porta `UpdateNetwork` (`QtUpdateNetwork`);
  troca pela porta `UpdateInstaller` (`ScriptUpdateInstaller` e o plano de cada sistema em
  `SystemUpdateInstaller.cpp`, com os auxiliares em `resources/update/`).
- `UpdateController` tem as regras: procura 2 minutos depois de abrir e uma vez por dia; pular
  versão; baixar só a pedido e fora do ar; um download em andamento para quando algo vai ao ar
  (`setOnAir`, ligado ao mesmo `OnAirWatch` de fechar o 4clip); "Reiniciar e instalar" pede
  `quitRequested` e a janela fecha pelo caminho normal; `applyOnQuit` (no `aboutToQuit`) deixa o
  auxiliar instalando quando há versão pronta e nada no ar.
- O QML (`UpdateChip`, `UpdateHost`, `UpdateDialog`, `SettingsAboutPage`, `UpdateTexts`) só lê estados e chama
  `Q_INVOKABLE`; os textos nascem no QML, no idioma atual. O `UpdateHost` fica na barra superior (o
  `Main.qml` não muda) e abre com `--open=updates` nas capturas.

## Configurações de áudio e vídeo

`AudioSettings` fica no preset (`audioSettings` no `.4clip`) e chega ao motor por
`loadProject` e `Engine::setAudioSettings`: na libobs, o `ObsAudioMixer` aplica saída de
monitoramento, atraso (sync offset) e mono forçado às fontes dos canais do mixer. O nível de
referência só muda os medidores do mixer.

### Padrões de áudio dos inputs novos

- `AudioSettings::newInputs` (`core/NewInputAudio`) guarda no preset os interruptores do cartão
  "Master e padrões": `muteNewCameras` e `newInputsFollowVideo` (chaves planas no bloco
  `audioSettings`; sem elas, preset antigo, valem `false` e `true`: o comportamento de antes).
- Viajam na struct até o motor, que os ignora; mudar só eles não chama `setAudioSettings`
  (`AudioSettings::sameForEngine`).
- Entram ao criar um input: `InputsController::newDraft` chama `NewInputAudio::applyTo`, com a
  fonte ligada pelo App (`setNewInputAudio`, lendo o `AudioSettingsController`). O mudo vai no
  rascunho e `add` → `addInput` leva ao motor. Mudar o padrão não mexe nos inputs que existem, e
  `duplicate` (não passa por `newDraft`) mantém o mudo do original.
- A ligação `setNewInputAudio` é obrigatória em todo ponto de composição que monte um
  `InputsController`: sem ela valem os padrões da struct (câmera com som), o que só serve aos testes.
- "Câmeras" são Câmera e NDI (`NewInputAudio::isCameraFeed`). Stream fica de fora (evento remoto
  com som próprio).
- "Áudio segue vídeo em novos inputs" é só guardado; o interruptor mostra o valor (ligado), mas
  fica desabilitado: todo input já segue o vídeo (a libobs só soma o program); o oposto, "Sempre
  ligado" por input, precisa de um canvas de áudio no `ObsEngine` (fase 2 do desenho, ainda não
  feita).

### Buses, roteamento e saídas de áudio

- **Mixagens** (`core/AudioMixes`): a libobs mistura até 6 saídas (`MAX_AUDIO_MIXES`). A 0 é o
  Master (o padrão de transmissão e gravação; o loudness mede só ela); 1–5 são os buses
  A–E. O mockup mostra A–G; a tela mostra A–E e explica o porquê.
- **Preset**: `AudioSettings::buses` (nome, ativo, saída física) e os fones (`headphonesDevice`,
  `headphonesMix`); `AudioChannel::mixes` (bits M, A–E; `"mixes": ["M","A"]` no `.4clip`). Preset
  antigo sem `mixes`: o canal vai ao Master e os `busA`/`busB` marcados continuam marcados; sem
  `buses`, todos desligados (o som não muda). `audioMix` (inteiro 0–5) em cada
  `streaming.destinations[]` e em `recording`; ausente (preset antigo) ou inválido: Master.
- **Roteamento** (`AudioRouting`, `App.audioRouting`): o canal guarda o que o operador marcou e o
  motor recebe só o Master e os buses ativos (`Engine::setAudioMixes`, só quando muda; também
  depois de `loadProject`). Desligar um bus tira-o do motor sem apagar as marcas. Bus desligado e
  a faixa do Master recusam envio. Conta os canais e os fones de cada bus (coluna Uso).
  Na libobs: `obs_source_set_audio_mixers` em cada fonte de canal (`ObsAudioMixer::setMixes`). As
  cenas dos inputs têm só o Master (`ObsInputScenes`): o som dos inputs nunca vai aos buses.
- **Canais do mixer** (`AudioChannelsController`, `App.audioChannels`): cada canal tem um id
  estável (`AudioChannel::id`, `AudioChannelId`), e motor, roteamento, medidores e API falam por
  ele, nunca pelo índice da faixa (que muda quando um canal sai). Preset antigo sem `"id"`: o
  `ProjectSerializer` dá um a cada canal na ordem das faixas (id repetido também ganha um novo).
  Criar, trocar o aparelho e remover vão ao motor por `Engine::addAudioChannel`,
  `updateAudioChannel` e `removeAudioChannel`; renomear não refaz a fonte. Limite de
  `MaxAudioChannels` (16) mais o Master. Com algo no ar (`OnAirWatch`), o canal novo entra mudo.
  Remover guarda o canal para o "Desfazer" (8 s no cabeçalho do mixer), que o devolve na mesma
  posição, com o mesmo id, aparelho, volume, mudo e envio. Na libobs (`ObsAudioMixer`), cada canal
  ocupa um canal de saída livre a partir do 10; a lista de faixas é lida também na thread de
  áudio (medidor do Master) e muda sob uma trava.
- **Aparelho de cada canal** (`AudioInputWatch`, a cada 3 s): `Engine::audioInputDevices` (na
  libobs, a lista do `coreaudio`/`wasapi`/`pulse`, com o número de entradas e o padrão vindos do
  Qt Multimedia). Aparelho que estava e sumiu: "Desconectado" e um aviso na faixa de avisos;
  ausente desde a abertura do preset: "Não encontrado". O canal nunca passa sozinho para outro
  aparelho; quando o dele volta, só a fonte é refeita (`updateAudioChannel`). Sem permissão do
  microfone (`MicrophoneAccess`, `QMicrophonePermission`): "Sem permissão".
- **Escuta de aparelhos** (`AudioInputProbe`, `Engine::startDeviceProbe`/`stopDeviceProbe`): só
  enquanto o popover do canal está aberto. Na libobs (`ObsDeviceProbe`), uma fonte de captura por
  aparelho (até 6) nos canais de saída 40+, com `obs_source_set_audio_mixers(0)` e sem
  monitoramento: o som é medido e não vai a nenhuma mixagem. "Quais entradas" (3-4, mono) fica
  para a etapa do filtro de mapa de canais: as fontes de captura da libobs não escolhem canal.
- **Som dos inputs no mixer** (`InputAudioState`, `App.inputSound`; `InputAudioController`,
  `App.inputAudio`): uma faixa por input com som (`InputKind::hasAudio`), depois dos canais, e o
  Master fixo à esquerda, fora da rolagem. "Som no ar" é uma regra só (`InputSound::state`):
  mudo ganha; senão está no ar com volume acima do mínimo e, em "Segue o vídeo", no program ou
  num overlay ou, em "Sempre ligado", com som no medidor; com som e sem sair é "tocando fora do
  ar"; o resto é "parado". No program e num overlay conta uma vez. O QML só mostra o estado.
  `InputAudio::volumeDb` (o fader da faixa, separado do ganho das Propriedades, como no vMix) e
  `InputAudio::mode` vão no `.4clip` (`volumeDb`, `audioMode`; preset antigo: 0 dB e "Segue o
  vídeo"); o motor recebe pelo `setInputAudio` de sempre e soma volume e ganho
  (`ObsAudioFilters`). Preset novo: câmeras e NDI nascem mudas (`NewInputAudio::muteCameras`);
  preset antigo sem a chave mantém o som.
- **"Sempre ligado"** (`InputAudio::Mode::AlwaysOn`, só com `Engine::supportsAlwaysOnInputAudio`):
  o som do input sai no Master mesmo fora do program. Na libobs (`ObsAlwaysOnAudio`), as fontes
  com som desses inputs ficam numa cena privada no canal de saída 48, com os itens em escala 0
  (nada aparece) e a cena só no Master. A libobs mistura uma vez só a fonte que também está no
  program (marca a repetida na árvore de áudio). Enquanto o input é "Sempre ligado", o vídeo tem
  `restart_on_activate` desligado (ao abrir o preset nada toca sozinho) e o `ObsMediaOnAir` faz o
  papel dele ouvindo a ativação da cena do input (program, transição, overlay, camada de outro
  input): ao entrar no ar, mídia parada ou no fim começa do início, pausada continua, a que já
  toca pelo ▶ segue de onde está; ao sair do ar, pausa. Lista: o `ObsSequencePlayer` carrega o
  item parado ao abrir e no avanço do operador fora do ar (com o recomeço desligado, a troca de
  arquivo da libobs dá play sozinha no tick: o player para de novo no sinal "update"). De volta a "Segue o vídeo", a libobs volta
  a cuidar disso (e, fora do ar, a mídia para: a libobs aplica a desativação depois, já com o
  recomeço religado). O ▶ começa
  do início uma mídia que nunca tocou (`ObsMediaMonitor`). Conferido com a libobs em
  `tst_obsalwayson`. A cena segura
  as fontes e entra no `ObsSourcesRebuild`. Regras no `InputAudioController`: virar "Sempre
  ligado" tocando fora do ar com algo no ar entra mudo; com algo no ar, um "Sempre ligado" soando
  sem estar no program avisa uma vez por input. Padrão por tipo (`InputAudio::defaultModeFor`):
  vídeo e lista nascem "Sempre ligado" (o ▶ fora do ar toca, como no vMix); câmera, NDI e o resto
  seguem o vídeo. Vale no rascunho novo, nos modelos, no exemplo e em preset sem `audioMode`.
  Arquivo só de som (mp3, wav...) nasce também sem repetir (`NewInputAudio::applyMediaDefaults`). O ▶ do cartão
  (`InputCardTransport`) toca qualquer input com mídia: em "Segue o vídeo" fora do ar o som fica
  retido. "Só vídeos e músicas" no "Som neste computador" ainda não: precisa de uma soma só dos
  inputs (um `audio_t` próprio, como o `ObsMasterBus`).
- **Som neste computador** (`ComputerOutputController`, `App.computerOutput`): mais uma rota de
  `Engine::setAudioOutputs` (Master → saída escolhida ou a padrão do sistema, que acompanha o
  macOS/Windows), somada às rotas do preset por `AudioSettingsController::setExtraRoutes`. Na
  primeira vez neste computador: ligado, com um aviso (com canal de mesa ou microfone no preset, o
  aviso fala de som em dobro e microfonia). Fones no mesmo dispositivo: os fones ganham e esta saída cala.
  Saída escolhida que some volta à padrão (conferido a cada 3 s, como as outras saídas). Toca
  "Tudo do Master" até a mixagem própria dos inputs (etapa 3).
- **Saídas** (`AudioSettings::outputRoutes`): cada bus ativo com saída física e os fones (Master
  ou bus ativo) viram uma rota {mixagem, dispositivo}, mandada por `Engine::setAudioOutputs`. No
  motor, `AudioMixOutputs` (src/engine) tem por rota um `AudioRing`, uma captura (`AudioTap`) e
  uma `AudioSinkPort` (src/platform). Rota que continua não corta; rota nova abre.
  - Captura na libobs: `ObsAudioTap` registra `obs_add_raw_audio_callback(mix, conversão, ...)`
    pedindo float planar estéreo na taxa do motor. O callback roda na thread de áudio da libobs e
    só copia para o anel (SPSC, sem trava e sem alocar; ~85 ms; se a placa atrasar, descarta).
    `obs_remove_raw_audio_callback` no destrutor garante que ninguém escreve num anel solto.
  - Porta: `QtAudioSink` (Qt Multimedia, id do dispositivo = UID do CoreAudio, o mesmo da libobs)
    com a API de callback do `QAudioSink` (`start(callback)` com `QSpan<float>`): o callback roda
    na thread de tempo real da placa e lê o anel direto. O modo pull com `QIODevice` não serve:
    o Qt chama `readData` na thread do app, e uma travada da interface cortaria o som.
  - Deriva de relógio: a libobs escreve pelo relógio do computador e a placa lê pelo dela.
    `AudioRingReader` (src/engine) segura a média do nível do anel perto de ~32 ms: fora da faixa,
    um bloco consome um quadro a mais ou a menos, esticado por interpolação linear, em vez de
    cortar áudio (anel cheio) ou tocar silêncio (anel vazio). Anel vazio (o motor parou): silêncio
    até juntar o alvo de novo.
  - Com `FOURCLIP_NO_DEVICES`, `SilentAudioSink` (aceita e não toca); nos testes, uma falsa. Nunca
    toca nos alto-falantes de quem roda testes e capturas.
  - É independente do monitoramento da libobs (um dispositivo só, global, e só dos canais).
    Monitoramento e fones no mesmo dispositivo tocariam os canais duas vezes com atrasos
    diferentes (eco): `AudioSettings::monitoringDevice` desliga o monitoramento e a tela avisa.
  - Fones numa mixagem indisponível (bus desligado) voltam ao Master (`AudioSettings::clamped`):
    nunca fones calados com a tela dizendo outra mixagem.
- **Saídas vigiadas** (`AudioOutputGuard`, a cada 3 s; o sistema não avisa):
  - Dispositivo que some (`AudioDeviceWatch`): monitoramento, saídas dos buses ativos e fones.
    Sumiu: aviso pelo canal de erro (um por uso); voltou: `Engine::reapplyAudioDevices(dispositivos)`.
  - Saída calada com o dispositivo presente (`Engine::silentAudioOutputs`: recusou abrir ou a placa
    parou com erro, como USB que solta e volta entre duas conferências, troca de taxa no sistema
    ou repouso): recria uma vez; continuando calada, avisa uma vez e espera o operador.
  - Só o que toca no dispositivo afetado é recriado: o monitoramento só se for o dispositivo dele,
    as outras rotas continuam sem corte. Escolher de novo a mesma saída também recria.
- **Solo nos fones** (aba Áudio das propriedades; mockup Properties e SettingsAudio, "Recebe o
  Solo nos fones de cada input"): a rota dos fones toca só o som de um input, pré-fader (como o
  PFL de uma mesa). Estado da operação, não do preset: abrir outro preset tira o solo.
  - Regra em `HeadphonesSolo` (`App.headphonesSolo`): só com fones (`AudioSettings::soloRoute`,
    a rota dos fones; coincidindo com a de um bus é a mesma saída física), só input conhecido com
    som (`InputKind::hasAudio`), um por vez; segue os fones (outro dispositivo ou mixagem) e sai
    quando eles somem, o input some ou outro preset abre. Não passa pelo rascunho do painel.
  - Motor: `Engine::setAudioSolo(rota, input)` (`NoInput` volta à mixagem). `AudioMixOutputs`
    troca só a captura da rota (`setSolo`), sem fechar a porta: o som não corta e a identidade
    da rota (que o `AudioOutputGuard` vigia) não muda. Rota criada depois já nasce em solo.
  - Na libobs: `ObsInputAudioTap` registra `obs_source_add_audio_capture_callback` na fonte que
    `ObsInputScenes::soloSource` escolhe (a primeira com som que não está calada por
    configuração; Lista: o item atual). O som chega depois dos filtros da aba (gate, equalizador,
    compressor) e antes do volume, do mudo e do atraso; a captura aplica o ganho da aba (volume
    da fonte) e ignora o mudo. O atraso (`delayMs`) não entra no solo. Uma fonte só: o anel tem
    um produtor. A captura segura a fonte, então tudo o que refaz ou remove fontes de inputs
    (`loadProject`, `updateInput`, `removeInput`, `setInputWebPage`) ou muda a fonte escutada
    (`setInputStreamAudio`) roda dentro de `ObsSourcesRebuild`, a guarda única de quem segura
    fontes de inputs: solta a captura do solo e o WAV do MultiCorder do input antes e os religa
    nas fontes novas depois. Antes de `ObsInputScenes` de propósito: a espera do
    `ObsSourceRelease` (câmera e porta de stream soltas antes de a nova abrir) fica lá dentro e,
    com a referência do solo, esgotaria o tempo com a câmera antiga aberta.
  - Por que não o monitoramento da libobs: é um dispositivo só, global, e serve aos canais do
    mixer (`obs_source_set_monitoring_type`); ligar o monitoramento de uma fonte de input a
    tocaria no dispositivo de monitoramento, não na rota dos fones.
  - Fonte que para fora do ar (Navegador com "Pausar fora do ar") deixa o solo mudo fora do ar.
- **Limiter do Master** (`AudioSettings::limiter` e `limiterCeilingDb`, -6 a 0 dBFS em passos de
  0,5; preset antigo: desligado, -1 dBFS). A libobs só aplica filtros em fontes, não na soma de
  uma mixagem; então o 4clip tem o próprio **Master do 4clip** (`ObsMasterBus`):
  - Raw callback na mixagem 0 com `allow_clipping` (a soma sem o corte em ±1) → `MasterBusFeed`
    (fila SPSC pré-alocada entre a thread de áudio da libobs e a do audio_t) → `PeakLimiter`
    (`src/core`, pico estéreo ligado, antecipação de 2 ms, liberação de 100 ms) → um `audio_t`
    próprio (`audio_output_open`, 1024 quadros por ciclo no mesmo relógio da libobs).
  - Leem esse audio_t: os AAC do Master (`ObsEncoders::createAudio(…, master)`: transmissão,
    gravação, replay e MultiCorder, por `obs_encoder_set_audio`), o loudness e os fones no
    Master (`ObsAudioTap` com `audio_output_connect`). Os buses A–E, o monitoramento da libobs
    e o teste de desempenho continuam no áudio da libobs, sem limiter.
  - Os timestamps da libobs vão junto; o encoder conta amostras, então a ponte entrega um bloco
    por ciclo, sempre: faltando bloco sai silêncio com o timestamp seguinte e o atrasado é
    descartado quando chega (dívida), e nunca descarta blocos guardados (adiantaria o som).
    `ObsMasterBus::logProblems` avisa no log (timer de estatísticas) blocos de silêncio ou
    descartados. Custa uma thread e ~43 ms + 2 ms de atraso de relógio, sem desalinhar.
  - A linha de atraso e a análise do limiter ficam sempre no caminho; ligar e desligar só passa de
    um ganho ao outro numa rampa de 2 ms (a antecipação), sem estalo nem pulo de tempo.
    Teto em pico de amostra (não true-peak): o AAC pode passar um pouco; -1 dBFS dá margem.
  - Ordem: `ObsEngine::Parts::masterBus` nasce logo depois do runtime e sai depois de tudo o que
    se liga a ele (fones, encoders, saídas, loudness) e antes do `obs_shutdown`. A libobs não
    troca o audio_t de um encoder ativo: ligar e desligar só muda atômicos lidos no ciclo.
  - Testes: `tst_peaklimiter` (teto, imagem estéreo, liberação, troca ao vivo, NaN, sem estalo),
    `tst_masterbusfeed` (ordem, silêncio com timestamp contínuo, dívida paga, fila cheia),
    `tst_audiovideosettings` (controlador, faixa e passo do teto, preset antigo) e, com a libobs,
    `tst_obsaudio` (o teto segura o Master com +24 dB de ganho e a ponte é contínua).
  "Master em mono" virou mono nos canais (a ponte deixaria fazer de verdade, etapa futura). O
  volume e o mudo do Master valem também nos buses (não há volume por mixagem).
- **Taxa de amostragem** (`SampleRateController`, QSettings `audio/sampleRate`, 44,1 ou 48 kHz):
  `obs_reset_audio` não pode rodar com fontes de áudio vivas, então a taxa só vale ao iniciar
  (`ObsEngine::Options::audioSampleRate` → `ObsRuntime`); a tela avisa "Vale ao reabrir o 4clip".
- **Transmissão e gravação**: cada destino (`StreamDestination::audioMix`) e a gravação
  (`RecordingSettings::audioMix`, que vale para o program, os ISOs do MultiCorder e o replay)
  escolhem o Master ou um bus. Um bus desligado vira Master na hora de começar
  (`AudioSettingsController::effectiveMix`, injetado como `EffectiveMix`, obrigatório, no
  `StreamingController` e no `RecordingController`; por isso o `AppController` cria as
  configurações de áudio antes das saídas; testes sem áudio passam `keepChosenMix`;
  `audioMixEffective` avisa a tela). Na libobs, `obs_audio_encoder_create(…, mixer)` fixa a
  mixagem na criação: `ObsEncoders::createAudio` recebe a mixagem e o audio_t do Master do 4clip
  (obrigatório; `ObsEncoders::mixAudio` é a regra única: Master lê o Master do 4clip, com o
  limiter; os buses, a libobs, sem limiter) e
  `ObsProgramEncoders` guarda o AAC por (taxa, mixagem); o encoder de vídeo
  não depende dela. Um bus leva só os canais do mixer enviados a ele (vídeos, páginas, vinhetas
  e stinger ficam só no Master), e a tela diz isso. Trocar a mixagem vale na próxima
  transmissão ou gravação (o replay religa, como em qualquer mudança de qualidade).
  `BusOutputUse` mostra na coluna USO quem escolheu cada bus e recusa desligar um bus usado por
  uma transmissão no ar ou pela gravação/MultiCorder/replay ativos. A trava olha a mixagem que
  foi ao ar (guardada na partida por `OutputController`, `MultiCorderController` e
  `ReplayController`), não a escolha atual: trocar a escolha no ar não destrava o bus. O
  `AppController` liga a trava com `AudioSettingsController::setBusLock` assim que as saídas
  existem; a recusa só avisa (`errorOccurred`), sem `busesChanged` (nada mudou; o switch volta
  pelo `Qt.binding`), e a API devolve o motivo. Abrir no ar um preset que desliga o bus em uso
  mantém o bus ligado, com aviso (`AudioSettingsController::reset`).
- **Medidor do Master**: o mais alto dos canais que vão ao Master de fato (bit M e sem mudo); o
  medidor da libobs mede a fonte antes do mudo e do roteamento.
- **API**: `ApiAudioFunctions` (nomes do vMix) e o `audio` do state/evento (`ApiAudioState`).

O formato de vídeo (`VideoFormat`) muda sem reabrir o projeto: `VideoSettingsController`
pede `Engine::setVideoFormat(formato, inputs)` e só adota o formato quando o motor confirma
por `Engine::videoFormatChanged` (que traz o formato anterior quando a placa recusa; o mesmo
sinal corrige o controlador quando `loadProject` recusa o formato de um preset). Na libobs,
`ObsEngine` faz `obs_reset_video` (e volta ao formato anterior se o novo falhar), ajusta o
preto do FTB (`ObsProgramBus::setFormat`) e refaz as fontes de cada input dentro das mesmas
cenas, então program, preview, overlays e displays seguem no ar; mídias recomeçam. A troca fica
travada (`locked`, pelo `OnAirWatch`) com gravação, transmissão, telão ou saída externa ligada.

O espaço e a faixa de cor (`VideoColor`: Rec. 709 ou Rec. 601; limitada ou completa) vão no
mesmo `VideoFormat` (`format.colorSpace`/`colorRange` no `.4clip`; preset antigo sem eles fica com
Rec. 709 limitada, o que o 4clip sempre usou), então seguem o mesmo caminho e a mesma trava:
`VideoSettingsController::setColorSpace`/`setColorRange` → `Engine::setVideoFormat` → confirmação
por `videoFormatChanged`. Na libobs, `ObsRuntime::resetVideo` passa a cor ao `obs_video_info`
(`ObsVideoColor`), e tudo que converte o vídeo para um encoder (gravação, transmissão,
MultiCorder, replay) segue. O telão, o preview e o program do 4clip são `obs_display` em RGB: a
faixa não muda o que eles mostram (a tela diz isso). Só a cor mudando (`VideoFormats::sameFrame`)
refaz o vídeo mas não as fontes (`tst_obsvideo` confere a mesma fonte); o replay ligado, porém,
recomeça e perde o trecho guardado, como na troca de formato (aviso na tela com `App.replay.active`). Rec. 2100 (HDR) aparece apagado na lista: o program é NV12 (8 bits) e HDR pediria
P010 e encoders HEVC de 10 bits.

O processamento (`VideoProcessing`, `videoProcessing` no `.4clip`; preset antigo sem ele usa os
padrões) segue o mesmo caminho: `Engine::setVideoProcessing(processing, inputs)` e confirmação
por `videoProcessingChanged`. Na libobs, a qualidade de redimensionamento (bicúbico, bilinear,
Lanczos) é o filtro dos itens das cenas (`obs_sceneitem_set_scale_filter`, por `ObsScaleFilter`
em todos os itens de `ObsInputScenes`), onde a imagem é de fato redimensionada: a fonte
enquadrada no canvas e o zoom da aba Posição. O `scale_type` do `obs_video_info` não serve: só
vale com saída de tamanho diferente da base, e o 4clip usa as duas iguais. Trocar o filtro não
refaz vídeo nem fontes. A decodificação por hardware é o `hw_decode` das `ffmpeg_source` de vídeo
e de lista (`ObsSourceFactory`, `ObsSequencePlayer`), lido só ao criar a fonte: trocar refaz só
os inputs de Vídeo e Lista (`VideoProcessing::needsNewSource`), que recomeçam. Com uma saída da
libobs ativa (`obs_video_active`), o motor recusa a troca como recusa a de formato. A
transmissão para um destino em outra resolução (720p de um projeto 1080p) também segue a escolha:
o `ObsStreamer` recebe o filtro (`setScaleType`, do `ObsEngine::setScaleQuality`) e o
`ObsEncoderScaling` liga o encoder ao vídeo, pede `obs_encoder_set_scaled_size` e
`obs_encoder_set_gpu_scale_type` com o filtro (a libobs cria um vídeo só para o encoder e o
solta quando ele para). Destino na resolução do program fica sem escala nenhuma. Vale para a
próxima transmissão (a escala só muda com o encoder parado, e o processamento já é travado no
ar). `Engine::gpuName()` mostra a placa (no `ObsEngine`, `gs_get_renderer` do contexto gráfico;
no simulado, "Simulado"); escolher a GPU fica desligado (o Mac tem uma só). O modo de baixa
latência aparece ligado e sem escolha: o único buffer das câmeras na libobs do Mac é o
`buffering` do plugin `macos-avcapture` (`obs_source_set_async_unbuffered`), que já vem desligado
nas três versões do plugin, e o `ObsSourceFactory::camera` o escreve desligado. Displays de um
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
  amostra × escala × fps do projeto / fps da amostra — é a CPU que o teste acrescentou ao 4clip
  aberto, por isso o cartão diz "CPU extra estimada"; as duas × (1 + 0,03 por input além dos 6 da
  cena de teste + 0,05 por câmera + 0,15 por destino de transmissão + 0,35 por ISO com imagem; o
  WAV de um input só de áudio não pesa), limitadas a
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

## Presets: o que o preset guarda

Inputs, abas, mixer, áudio,
gravação, roteiro, layout da janela e transições vão sempre; três partes são escolha do operador
no diálogo Salvar preset (`PresetContents.qml`, "O que o preset guarda"), em `PresetParts`
(`Project::parts`):

- `streaming`: destinos, qualidade, encoder, áudio, reconectar e gravar junto (`StreamSettings`).
  As chaves de transmissão nunca entram: ficam no cofre do sistema (`SecretStore`) pelo `id` do
  destino, e o preset só leva o `id`;
- `shortcuts`: os atalhos "só neste preset" (os gerais ficam neste computador);
- `outputs`: saídas externas e multiview (`OutputSettings`: layout, quadros, telão).

No arquivo, `"parts": ["streaming", "shortcuts", "outputs"]` lista as que ele guarda e só essas
chaves são gravadas. Ao abrir, parte de fora fica com o padrão (mesmo que o arquivo traga a chave,
editado à mão); preset sem `"parts"` guarda todas e abre como sempre abriu. `"parts"` é um campo a
mais, não uma versão nova (`ProjectSerializer::CurrentVersion` continua 1): um 4clip anterior ignora
o campo e abre a parte que falta com o padrão, o mesmo resultado, então o preset regravado continua
abrindo nele.
O `PresetsController` guarda as partes do preset aberto (`parts`, só leitura no QML; vindas do
`.4clip` ao abrir; modelo novo: todas) e as aplica em todo salvamento dele, o automático incluso,
porque o `AppController::currentProject()` não as conhece. O diálogo passa as partes escolhidas no
`saveAs` (ou no `MediaPackController::saveAs`), e elas só passam a valer se o arquivo foi gravado:
salvamento que falha, recusado pelo treino ou cópia cancelada não muda nada. `reopen` (tour) não
mexe nelas. Com uma parte fora do preset aberto, as telas Transmissão, Atalhos e Saídas mostram
`PresetPartNotice` ("Este preset não guarda…"), com "Incluir no preset" (`includePart`). Webhooks ficam para a etapa 5.

**Canais de overlay** (`core/OverlayChannels.h`): são 3 (`OverlayChannelCount`; lower third, logo
e versículo cobrem o uso real). Presets, atalhos e gatilhos de versões até a 0.2.3 tinham 4
(`LegacyOverlayChannelCount`): ao abrir, o overlay 4 ligado fica desligado (`readOverlays` só lê
os canais que existem), o OV4 dos itens da Programação some (`overlaysFromList`), e atalho ou
gatilho que apontava para o canal 4 sai da lista (`Shortcut::fromList`, `Trigger::fromList`). A
API recusa `OverlayInput4`/`4In`/`4Out` com o motivo, em vez de "função desconhecida". O espaço
do botão 4 no cartão do input virou a engrenagem de opções (o mesmo que o botão direito).

## Presets: modelos por tipo de evento

A coluna "Começar" da tela de presets mostra os modelos em duas seções: **Por tipo de evento**
(Culto, Conferência ou palestra, Casamento, Podcast ou entrevista) e **Outros
modelos** (Evento com 2 câmeras, Transmissão simples e o exemplo). Cada modelo é um `Project`
montado em C++, no idioma atual da interface. "Culto" é a **única exceção** à regra "evento em vez
de culto" (pedido do usuário): vale só para o nome desse modelo; a descrição e os outros textos
continuam com "evento".

- `ProjectTemplates.cpp` é só o registro: uma lista de `{info, create, pluginSlots}` na ordem da tela. Modelo
  novo = um par `.h/.cpp` em `src/core/templates/` (`ChurchTemplate`, `ConferenceTemplate`…) e uma linha
  no registro. `ProjectTemplate::section` (`Start`, `Basic`, `Event`, `Example`) vai ao QML como
  `section` ("start", "basic", "event", "example"); o QML só filtra a lista por ela: "start" é o
  preset vazio (botão próprio em "Começar"), "event" vai a "Por tipo de evento", "basic" e
  "example" a "Outros modelos".
- As peças comuns ficam em `TemplateParts` (câmera no aparelho padrão ou sem aparelho, título,
  lower third, mídias sem arquivo, canais de áudio, roteiro em blocos). Todos os arquivos usam
  `TemplateText::tr`, que mantém o contexto de tradução `ProjectTemplates`.
- Regras de todo modelo (testadas em `tst_projecttemplates`): ids únicos, abas existentes,
  program, preview e overlays apontando para inputs que existem, roteiro em blocos seguidos, no
  máximo um canal de áudio no aparelho padrão, **nenhuma saída externa ligada**, e o projeto salvo
  e reaberto continua igual.
- Regras só dos modelos de evento (seção `Event`): program na câmera do aparelho padrão (abre com
  imagem) e preview em outra câmera, **nenhum overlay ligado** (título em tela cheia cobre a câmera e imagem sem
  arquivo escreve "sem arquivo" no canto; os dois iriam ao ar) e **nenhum input de plugin** saído
  do `create` (o core não sabe que plugins estão ativos). Um modelo pode declarar **vagas de
  plugin** (`TemplatePluginSlot`, `ProjectTemplates::pluginSlots`): o input substituto do core
  vira o input do plugin, com o mesmo id, nome, abas e posição, só se o plugin estiver ativo
  (`TemplatePluginSlots::apply`, chamado pelo `PresetsController::newFromTemplate` com o gancho
  `Hooks::pluginActive`, que o `AppController` liga ao `PluginRegistry::isActive`). Os ids do
  plugin e do tipo são texto, como os `pluginAction` dos atalhos. Só o Culto tem vagas: as letras
  (input 9, aba Louvor, bloco Louvor do roteiro) são a vaga do Meu Hinário (`br.com.meuhinario`,
  tipo `hymnal`) e o versículo (input 10, aba Palavra, bloco Palavra) a da Bíblia
  (`br.com.meuhinario.biblia`, tipo `bible`); com os plugins desligados ficam lower thirds comuns,
  editados à mão. Os dois ficam no fim da lista para os ids dos outros inputs não mudarem. Os
  testes `tst_mh_template` e `tst_bb_template` conferem que o texto do core bate com o plugin.
  Nenhum input entra num overlay sozinho; o casamento grava junto com a
  transmissão; o podcast põe o program na saída de câmera virtual (procurada pelo destino),
  desligada. "Master + bus A" só pré-roteia: o bus A continua desligado até o operador ligá-lo.
- Por que C++ e não `.4clip` embutido: o `.4clip` congelaria o idioma, envelheceria calado quando o
  formato muda e teria mídias relativas a uma pasta `:/` que não existe. Modelos do usuário
  ("Salvar como modelo", `.4clip` numa pasta própria) ficam para uma etapa seguinte.

## Presets: mídias

- Campos de arquivo de um input, num lugar só: `MediaPaths` (`settings.file` de Imagem, Vídeo e
  Slides; `file` de cada item de `settings.items` da Lista). Arquivos faltando (`MissingMedia`),
  "Localizar…", caminhos relativos e empacotar passam todos por ele: um tipo novo que guarde
  arquivo entra ali e ganha tudo isso.
- **Caminhos no `.4clip`:** absolutos ou relativos à pasta do `.4clip` (`/` em qualquer sistema).
  `PresetFiles::save` grava relativo só o que está numa pasta de mídias empacotadas logo dentro
  da pasta do `.4clip` (`<qualquer nome> - mídias/`, `MediaPackPlan::isPackedMedia`: a deste preset,
  a de outro salvo ao lado ou a de um `.4clip` renomeado); todo o resto fica absoluto, mesmo numa
  subpasta comum (copiar só o `.4clip` para outra pasta do mesmo computador continua valendo). `PresetFiles::load` resolve os relativos contra a
  pasta do `.4clip`, então o resto do 4clip só vê caminhos absolutos. Preset antigo (só absolutos)
  abre igual; a versão do formato não mudou (`fourclip: 1`).
- **Localizar…** (`MissingMediaController`, `App.missingMedia`): valida o arquivo escolhido
  (`MediaRelocation::compare`: existe; mesmo tipo de mídia — imagem, vídeo/áudio ou a mesma
  extensão, como PDF; outro nome vale com aviso), troca o caminho em todos os inputs que o usam e
  procura os outros faltando a partir do lugar novo (`MediaRelocation::plan`: mesma estrutura
  abaixo da pasta raiz que mudou, ou o mesmo nome na pasta nova — este só para nomes que o
  projeto não usa em pastas diferentes, para não trocar um "abertura.mp4" pelo outro). Com outro
  nome, o detalhe da grade ("Imagem · logo.png") passa a mostrar o nome novo. Num preset da tela de presets a
  troca é **gravada no `.4clip` na hora** (`PresetFiles::relocate`: edita o JSON direto com
  `QSaveFile`, sem passar pelo `Project`, para não perder inputs de plugin ausente nem campos de
  versões mais novas); se esse preset é o aberto, os inputs abertos mudam junto. No projeto
  aberto (painel de propriedades; o cartão mostra "ARQUIVO FALTANDO" pelo papel `missingFiles`
  do `InputModel`), o input é trocado no modelo e a fonte recriada no motor; o `.4clip` muda no
  próximo salvamento. Um input visível agora (program, entrando numa transição, overlay ou camada
  de um deles) não é recriado na hora (`OnAirSourceUpdates`): a Lista que toca não volta ao
  começo; a fonte nova entra quando ele sai do ar, e a tela avisa.
- **Empacotar mídias** (`MediaPackController`, `App.mediaPack`): `MediaPackPlan` lista as mídias
  existentes e o destino em `<pasta do .4clip>/<nome do .4clip> - mídias/` (nome fixo, não
  traduzido; nomes iguais de pastas diferentes ganham " (2)"; o que já está na pasta fica como
  está; um arquivo diferente que já existe lá — de outro preset, posto à mão, de um original que
  mudou — nunca é sobrescrito: a cópia ganha o próximo sufixo livre). O espaço livre (`QStorageInfo`, injetável nos testes) é conferido antes. `MediaPackJob`
  roda o `MediaCopier` numa `QThread`: cada arquivo vai para `.part` e só é renomeado inteiro
  (troca atômica), com a data do original; cópia com mesmo tamanho e data (folga de 2 s, do FAT32
  dos pendrives) não é refeita. Cancelar ou erro no meio
  não grava o `.4clip`; no fim, `PresetsController::saveAsPacked` grava com os caminhos
  empacotados (relativos). O mapa original → empacotado vale só para os próximos salvamentos
  nesse mesmo `.4clip` (o automático incluso), que nunca copiam nada; um "Salvar como" comum para
  outro arquivo grava os originais, e abrir outro preset esquece o mapa. O projeto
  aberto continua usando os originais (nada é recriado no motor no meio do evento).

## MultiCorder e replay

Opções no preset, junto da gravação (`MultiCorderSettings` dentro de `RecordingSettings`, chaves
`isoInputs`, `isoQuality`, `isoWithRecording`, `replayEnabled`, `replaySeconds` no mapa
`recording` do `.4clip`; preset antigo sem elas usa os padrões, ids que não abriram saem da lista,
duração fora de 10–120 s é ajustada). Tela: Configurações › Gravação (`RecordingIsoCard`,
`RecordingReplayCard`, `RecordingDiskCard`).

- **Nomes:** o mesmo padrão da gravação, com `{input}` (nome do input limpo para arquivo; "Program"
  na gravação principal) e `{contador}` (001, 002…, o primeiro livre na pasta). ISO sem `{input}`
  no padrão ganha "_{input}"; o replay usa `{input}` = "Replay" e ganha "_{contador}" quando falta
  (`RecordingSettings::FileNaming`, caminho livre por `RecordingController::filePath`). Os ISOs de
  uma partida reservam os caminhos entre si (dois inputs com o mesmo nome: " (2)" ou o próximo
  contador), e as partes da gravação dividida usam o mesmo `{contador}` do primeiro arquivo. O WAV
  de um input só de áudio (`FileNaming::isoAudio`) tem o nome do ISO com a extensão `.wav`.
- **Disco:** GB/h pelo bitrate do encoder (`RecordingSettings::videoKbps` + AAC), o mesmo cálculo
  da gravação: ISO "igual ao program" ocupa o mesmo; ProRes 422 Proxy, 45 Mbps. "Cabe
  aproximadamente" divide o espaço livre por program + ISOs; as faixas (< 4 h, < 12 h) vêm do
  `RecordingController::diskLevel`. A memória do replay é a taxa do program × segundos. Na tela, o
  ProRes usa a referência de 1080p30 (45 Mbps); o teto de memória do replay na libobs usa a taxa
  real do formato (`ObsEncoders::expectedVideoKbps`). O WAV (input só de áudio) conta 2304 kbps
  (PCM 24 bits estéreo a 48 kHz de referência, ≈ 1,04 GB/h), com qualquer qualidade do ISO; os
  inputs só de áudio chegam ao `RecordingController` por `setAudioOnlyInputs` (dado derivado dos
  inputs, mantido pelo `MultiCorderController`, fora do preset).
- **MultiCorderController** (`App.multiCorder`): lista de todos os inputs, com `audioOnly` nos que
  só têm som (um Vídeo/áudio com arquivo de som, `MultiCorderSettings::contentOf`): esses gravam
  WAV (`IsoTarget::content = AudioOnly`), como no vMix. Marcar, ligar e
  desligar (botão do rodapé, atalho sem tecla de fábrica, `StartMultiCorder`/`StopMultiCorder`).
  Sem inputs marcados recusa com mensagem. Com "junto com a gravação", REC liga os ISOs quando o
  motor confirma a gravação e os desliga ao parar (um MultiCorder ligado à mão continua, mesmo
  depois de um início do REC que o motor recusou). Input apagado sai das marcas (e das contas de
  disco); input que passa a ser só de áudio continua marcado e passa a contar como WAV. Abrir
  outro preset para o MultiCorder (os ISOs gravam as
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
  `obs_encoder_set_video` no vídeo do view → `ffmpeg_muxer` (MP4/MOV fragmentado). O som é o AAC
  da mixagem da gravação (no Master, o Master do 4clip com o limiter), o mesmo da gravação. Parar:
  `obs_output_stop` em todas; quando a última avisa "stop", solta saída e encoder, faz
  `obs_view_set_source(view, 0, nullptr)`, `obs_view_remove` (a libobs libera o vídeo na thread
  de render) e `obs_view_destroy`. O view segura a cena: `dropInput` (input apagado) e `abort`
  (outro preset) fecham com `obs_output_force_stop` antes de a cena sair. `ObsReplayBuffer` usa
  `replay_buffer` com `max_time_sec` e `max_size_mb` (2× a estimativa pela taxa real + 64 MB);
  salvar troca `directory`/`format`/
  `extension` da saída (o nome escolhido pelo 4clip, com % escapado) e chama o proc `save`; o sinal
  `saved` leva ao `get_last_replay`, e o caminho chega na thread do Qt. Sem `saved` em 20 s, falha.
  Encoders do program: `ObsProgramEncoders` é o dono único do encoder de vídeo (por codec e taxa) e
  do AAC; gravação e replay com a mesma qualidade usam o mesmo encoder (como o OBS), e outra
  qualidade com o atual em uso ganha um só para si. Depois de `obs_reset_video` os guardados são
  esquecidos (a libobs não troca o vídeo de um encoder já usado). `tests/tst_obscaptures` (só no
  build com libobs, um .app com a libobs dentro) grava ISO, salva replay, confere o ISO de um input
  apagado e de outro preset, dois saves seguidos e o encoder compartilhado.
- **WAV na libobs:** um input só de áudio não tem view nem encoder. `ObsAudioIsoSet` (dono dos
  `ObsAudioIsoFile`) liga `obs_source_add_audio_capture_callback` na fonte de mídia do input
  (`ObsInputScenes::mediaSource`): som depois dos filtros da aba Áudio, antes do volume e do mudo
  (o mudo é ignorado: material bruto, como a imagem ISO). O relógio e o disco ficam no
  `TimedWavFile` (`src/media`, sem libobs, testado sozinho): o callback, na thread de áudio, só
  escreve num `AudioRing` (2 s); um `QTimer` de 100 ms na thread do Qt passa o anel para o
  `WavWriter` (PCM 24 bits estéreo na taxa do motor, cabeçalho reescrito a cada ~1 s para o
  arquivo tocar mesmo se o Mac travar) e completa com silêncio o tempo em que a fonte não tocou
  (`AudioTimeline`, tolerância de 250 ms), para o WAV ficar no tempo dos MP4. O silêncio vai
  ANTES do som que espera no anel (a conta soma o que está no anel ao que já foi gravado): o som
  que volta depois de uma pausa fica no fim do intervalo, sem corte no meio e sem adiantar. Mídia
  parada (fora do ar com `restart_on_activate`) vira silêncio. `updateInput` refaz a fonte: o
  `ObsSourcesRebuild` solta o WAV antes e liga na fonte nova depois. Input
  apagado e outro preset fecham o WAV como os vídeos; só WAV, o `stop` avisa `state(false)` na hora.
  O RIFF tem 32 bits: passando de ~4 GB (~4 h a 48 kHz) o arquivo para com aviso (sem RF64).
  `tests/tst_wavwriter` confere o formato, o relógio e o lugar do silêncio; `tests/tst_obsaudioiso` (build com libobs)
  grava o WAV, edita, apaga o input e troca de preset no meio.

## Envio para a nuvem

Envio automático das gravações (S3 e compatíveis; Google Drive), em `src/cloud/`.
A gravação continua no disco local; o envio vem depois, de um arquivo fechado por vez.

- `CloudDestination`: interface do provedor (abrir sessão, retomar a partir de um estado JSON
  salvo, enviar um pedaço num offset, concluir conferindo a integridade, desistir, testar a
  conexão, cancelar o envio em andamento). Respostas `CloudResult`: Ok, Retry (passageiro),
  Restart (sessão sumiu no provedor ou a conferência não bateu: recomeça do zero), Failed,
  Cancelled. Provedor novo = uma classe nova devolvida por `CloudSettingsController::destinations`.
  Os pedidos têm uma `RequestLane`: `cancel()` (pausa) só derruba os de Transfer, os do arquivo
  que sobe; testar conexão e desistir de um envio (Control) seguem até o fim.
- Erros para o operador são `CloudMessage` (contexto e texto-fonte do `tr()` mais os valores):
  a fila guarda assim, e o texto sai no idioma atual só ao mostrar (`UploadQueueModel::retranslate`
  avisa só o papel do erro). Quem cria marca o texto com `QT_TRANSLATE_NOOP`.
- S3: `SigV4Signer` (assinatura AWS SigV4 feita à mão, pura, testada contra os exemplos publicados
  pela AWS), `S3Config` (endpoint, balde, região, prefixo com `{preset}`/`{data}`, endereço no
  caminho ou no nome do servidor, automático), `S3Client` (pedidos assinados pelo
  `QNetworkAccessManager` injetado), `S3Xml`, `S3UploadState` (chave, uploadId, partes) e
  `S3Destination`: sempre multipart (partes de 8 MiB; mínimo 5 MiB do S3), `Content-MD5` e
  SHA-256 por parte, retomada por ListParts (o servidor manda: só as partes contíguas do tamanho
  certo valem; chave só de escrita, com 403 no ListParts, segue com as partes guardadas e, se o
  Complete recusar com InvalidPart, recomeça), CompleteMultipartUpload e HEAD no fim conferindo
  tamanho e ETag. Endereço sem esquema é https; http só para servidor na rede local (loopback,
  rede privada, `.local`). Erros passageiros vêm também no corpo XML, em qualquer status
  (InternalError, SlowDown, ServiceUnavailable, RequestTimeout); RequestTimeTooSkewed faz o
  `S3Client` assinar com a hora do servidor (cabeçalho Date) e tentar de novo.
- Google Drive: `GoogleApp` (`GoogleEndpoints`, injetáveis; `GoogleAppCredentials`: client ID da
  opção de build `FOURCLIP_GOOGLE_CLIENT_ID`/`FOURCLIP_GOOGLE_CLIENT_SECRET` ou das variáveis de ambiente de
  mesmo nome, que vencem; sem ele o Drive fica indisponível com o motivo), `DriveAuth` (OAuth 2.0 de
  app desktop com Qt NetworkAuth: `QOAuth2AuthorizationCodeFlow` com PKCE S256, retorno em
  `QOAuthHttpServerReplyHandler` em 127.0.0.1 numa porta livre, escopo `drive.file`, navegador
  injetável; refresh token no `SecretStore` em `cloud/google/refresh`, access token só na memória e
  renovado quando vence ou quando o Drive responde 401; desconectar apaga e revoga), interface
  `AccessTokenSource`, `DriveClient` (pedidos com Bearer), `DriveConfig` (pasta: id e nome, em
  `cloud/drive`), `DriveFolders` (listar e criar pastas), `DriveUploadState` (URL da sessão,
  tamanho, id do arquivo) e `DriveDestination`: envio resumable em pedaços múltiplos de 256 KiB
  (8 MiB), 308 + `Range` diz o que chegou, retomada com `Content-Range: bytes */total`, sessão
  expirada (404/410) recomeça; no fim, `size` e `md5Checksum` do arquivo criado contra o MD5 local
  (`FileDigest`, no QThreadPool); arquivo que não confere é apagado do Drive e enviado de novo.
- `UploadJob` (arquivo, tipo program/ISO/replay, destino, estado pendente/enviando/pausado/
  enviado/falhou, bytes confirmados, estado de retomada, tentativas, erro, onde ficou, quando
  confirmou) e `UploadQueue`, gravada a cada mudança por `UploadQueueStore` (JSON com
  `QSaveFile`, sem segredos). O que enviava quando o app fechou volta como pausado e retoma.
- `UploadRunner` leva um arquivo até o provedor: `FileChunkReader` lê cada pedaço e calcula MD5 e
  SHA-256 no QThreadPool (QtConcurrent) e, antes de concluir, confere de novo tamanho e data do
  arquivo local: se a gravação ainda escrevia o fim dele, desiste da sessão e recomeça com o
  tamanho novo. O limite de banda vale no fio: o corpo dos pedidos de Transfer é um `PacedBody`
  (QIODevice que o Qt lê aos poucos; cada bloco de 16 KiB espera a vez no `BandwidthLimiter`,
  token bucket com 1 s de folga e relógio injetável, 0 = sem limite). Nada bloqueia: a espera é
  agendada no `CloudClock` e a leitura devolve 0 até o readyRead.
- `UploadDispatcher`: um envio por vez, novas tentativas com espera crescente (30 s, 2 min,
  10 min, 30 min, 1 h; 6 falhas seguidas e falhou; o envio que avança entre uma falha e outra zera
  a conta), recomeços do zero contados à parte (o primeiro na hora, o segundo espera; depois de 2,
  falhou: cada um reenvia o arquivo inteiro), arquivo que sumiu vira falha clara, arquivo de um destino que ainda não está
  pronto (sem segredo, conta ou pasta) espera na fila sem gastar tentativas, "tentar de
  novo" e remover (desiste da sessão no provedor). A espera que dispara antes da hora (timer
  "coarse", ajuste do relógio) é agendada de novo.
- `UploadGate`: envio ligado e, com "enviar só quando a transmissão parar" (padrão ligado),
  nenhuma transmissão no ar. A transmissão que começa no meio pausa o envio na hora (o pedido em
  andamento é abortado) e ele retoma de onde parou quando ela termina.
- `LocalCleanup`: apaga a cópia local só depois de confirmada e só com "apagar local após N dias"
  ligado (padrão: nunca), contando da confirmação.
- `CloudSettings`/`CloudSettingsStore`: opções deste computador no QSettings (`cloud/…`), o
  segredo do S3 no `SecretStore` (`cloud/s3/secret`). Dois controladores: `CloudSettingsController`
  (`App.cloudSettings`) guarda e aplica as opções e monta os destinos (S3, Drive com a conta do
  Google) e o limite de banda deles; `CloudUploadController` (`App.cloudUpload`) é a fila: recebe
  as gravações fechadas (`enqueue`) e o estado da transmissão (`setStreaming`), sobe pelo
  `UploadDispatcher` e apaga as cópias vencidas. `CloudClock` é o relógio e a agenda injetáveis.
  Testes: `tst_sigv4`, `tst_s3config`, `tst_s3upload` e `tst_cloudupload` (S3 falso em 127.0.0.1,
  `tests/FakeS3Server.h`), `tst_cloudsettings`, `tst_driveupload` (Google falso em 127.0.0.1, OAuth e Drive,
  `tests/FakeGoogleServer.h`), `tst_uploadqueue`, `tst_bandwidthlimiter`.
- Ligação com o resto do 4clip: o motor avisa `Engine::recordingFileClosed(path)` para cada parte
  que a gravação dividida fecha e para o último arquivo ao parar (também quando para com erro, se o
  arquivo ficou no disco com conteúdo, como o MultiCorder faz com as faixas ISO). No `ObsRecorder`
  vem do sinal `file_changed` da `ffmpeg_muxer` (calldata `next_file`: o anterior é o que fechou) e
  do `stop`; ele só tem os callbacks da libobs, e o `ObsEngine` emite os sinais na thread do Qt,
  esperando `ObsRecorder::PartSettleMs` (3 s) antes de avisar a parte, porque o ffmpeg-mux ainda
  termina de escrevê-la (se ainda assim o arquivo crescer, o `UploadRunner` recomeça).
  O `MultiCorderController` avisa `recorded(paths)` ao parar. `CloudUploadFeed`
  (`src/controllers`) leva essas gravações, os replays salvos (`replaySaved`) e o estado da
  transmissão (`OutputController::streaming`) ao `CloudUploadController`, com o preset aberto e o
  destino que ele escolheu (`RecordingSettings::cloudDestination`: vazio = o deste computador,
  `s3`, `drive` ou `none`; presets antigos não têm o campo). Só entra na fila o que o envio
  ligado aceita (program sempre; ISO e replay pelas opções) e com o destino pronto.
- Tela: `App.cloudSettings` tem `settings`/`update(fields)` (`CloudSettings::toMap`/`withFields`),
  `saveS3Secret`/`hasS3Secret`, `destinationProblems` (o que falta em cada destino, também para o
  destino escolhido pelo preset), `testConnection` (+ `testing`, `connectionTested`; o resultado
  some com `destinationChanged`), `chooseDriveFolder` e `google`, o `GoogleAccountController`
  (conectar, desconectar, listar e criar pastas; pasta criada vira o destino). `App.cloudUpload`
  tem `status` (ready, disabled, streaming, paused), `paused` e `pause`/`resume` do operador
  (`UploadGate::Reason::Paused`), `retry`/`remove` e `uploads`, o `UploadQueueModel`
  (`dataChanged` só com os papéis que mudaram; link só no Drive, o S3 é privado). Avisos: `notice`
  vai para `App.notice` (enviado ou desistiu); `uploaded(job)`/`uploadFailed(job)` levam aos
  webhooks `recording.uploaded` (arquivo, tipo, preset, tamanho, provedor e balde/chave do S3 ou
  pasta/id/link do Drive) e `recording.upload_failed` (com o erro), por `CloudWebhookEvents`. A fila fica em `AppData/cloud/uploads.json` (com
  `FOURCLIP_SETTINGS`, numa pasta ao lado do .ini) e continua ao abrir. Teste: `tst_cloudfeed`.
- Tela: três cartões em Configurações › Gravação (`qml/RecordingPage.qml`), sem regra no QML.
  `RecordingCloudCard` liga o envio, escolhe o destino (`CloudS3Form` com `CloudSecretField`;
  `CloudDriveForm` com `CloudGoogleAccountRow`, a linha "Contas conectadas", e
  `CloudDriveFolderField`), testa a conexão (`CloudConnectionTest`) e escolhe o destino do preset
  (`CloudPresetDestination`, pelo `App.recording.update`). `RecordingCloudRulesCard` traz as regras
  (`CloudBandwidthField` em Mbps, `CloudLocalCleanupField`) e `RecordingCloudQueueCard` a fila
  (`CloudQueueRow`, `CloudProgressBar`), com pausar/retomar e "Tentar de novo". Desligado, o
  cartão mostra só o interruptor; a fila aparece com o envio ligado ou com itens nela.
  Guia do operador para cada provedor: [NUVEM.md](NUVEM.md).

Threads e segredos, em resumo:

- Thread da interface: fila, despacho, portão, limite de banda e todos os pedidos de rede
  (`QNetworkAccessManager`, assíncrono). Nada ali lê arquivo grande nem calcula hash.
- QThreadPool: leitura de cada pedaço com MD5/SHA-256 (`FileChunkReader`) e o MD5 do arquivo
  inteiro no fim do Drive (`FileDigest`). A thread de vídeo da libobs nunca é tocada: o motor só
  avisa o arquivo fechado.
- Segredos: o segredo do S3 (`cloud/s3/secret`) e o refresh token do Google
  (`cloud/google/refresh`) ficam só no `SecretStore` (cofre do sistema). O QSettings guarda o
  resto das opções; a fila (`uploads.json`) guarda o estado de retomada (uploadId e partes do S3,
  URL da sessão do Drive), nunca um segredo. O access token do Google vive só na memória.

## Transições

Para o operador: Configurações › Transições (os 4 botões) e "Transição ao entrar" no input. Para
quem integra: [API.md](API.md) (funções e obs-websocket) e [WEBHOOKS.md](WEBHOOKS.md).

### Domínio (`src/core`)

- `TransitionSpec` (`Transition.h`): tipo (`TransitionKind`: Cut, Fade, Merge, Wipe, Stinger),
  duração, direção do Wipe (`WipeDirection`: de onde a imagem nova entra) e `StingerSettings`
  (vídeo com alfa, ponto de corte em ms ou %, trilha opcional tocada no Master). Limites em
  `normalized()`: Cut sempre 0 ms, os outros entre `MinDurationMs` e `MaxDurationMs`, ponto de
  corte entre 0 e 100 % (ou até `MaxCutPointMs`). Mapa tolerante (`toMap`/`fromMap`): campo
  faltando fica com o padrão. Os enums só crescem no fim (os nomes vão para o preset).
- `TransitionButtons` (`TransitionButtons.h`): os 4 botões do painel (`Project::transitions`,
  chave `"transitions"` do .4clip). Preset antigo, lista curta ou tipo desconhecido = os de
  fábrica daquela posição (Fade 500, Merge 1000, Wipe 800 da esquerda, Stinger 1200 sem vídeo).
  Nome exibido = o nome do tipo do vMix (não traduzido), numerado quando repetido ("Stinger 1",
  "Stinger 2"). `TransitionButtonList::indexNamed` aceita o nome do botão e também o nome só do
  tipo ("Stinger" = o primeiro Stinger), para atalhos e chamadas de API gravados antes da
  numeração; `indexOfKind` dá o n-ésimo botão de um tipo (Stinger1..4 do vMix).
- `Input::transition` (opcional, chave `"transition"` dentro do input e do rascunho): a transição
  própria do input, usada quando ele entra por Quick Play (e pelo duplo clique, que usa o Quick
  Play), como no vMix.
- `PlayableTransition` (`TransitionFallback.h`): o que de fato roda. Stinger sem vídeo vira Fade
  com a mesma duração, sem aviso (o botão mostra `needsVideo`); vídeo que sumiu do disco vira
  Fade com `Fallback::MissingVideo`. Recebe uma função "o arquivo existe?" (os testes trocam o
  disco por uma lista).
- Os vídeos e trilhas de stinger são mídia do preset (`MediaPaths::filesOf(Project)`): caminho
  relativo nas mídias empacotadas, "Empacotar mídias" (`MediaPackPlan::make(Project)`) e a
  contagem de arquivos faltando (`MissingMedia::missingIn(TransitionButtons)`); os do stinger
  próprio de um input entram pelo `filesOf(Input)`.

### Controladores

- `TransitionsController` (`App.transitions`): a configuração dos 4 botões. `buttons` (um mapa
  por botão para o QML), edição por botão (`setKind`, `setDuration`, `setWipeDirection`,
  `setStingerVideo`/`Audio`, `setCutPoint`/`Unit`) com validação e limites, `setButton` e
  `swapButtons` para a API. `buttonsChanged`/`changed` só quando um valor muda de fato
  (`changed` marca o preset como modificado; `reset` ao abrir preset não marca). `forAir(spec)`
  aplica o `PlayableTransition` e emite `warning` quando o vídeo do stinger sumiu (o App mostra
  como aviso).
- `SwitcherController`: preview, program e T-bar; lê os botões do `TransitionsController` (um
  lugar só). Quick Play e `take()` usam a transição própria do input que entra, senão o botão 1;
  `runTransition(nome)` o botão com esse nome. A T-bar usa a configuração atual do último botão
  usado (ou a spec do input, se veio dele; depois de um Cut, o botão 1). `lastTransition` é o
  nome exibido e `lastTransitionSpec` o que de fato foi ao ar (Stinger sem vídeo ou que caiu no
  motor aparece como o Fade que rodou); os dois já estão certos quando `programIdChanged` sai
  (webhooks e API leem deles). `activeTransition` ({kind, wipeDirection}) é o que o motor está
  rodando: o `ProgramComposite` desenha o efeito a partir dele, nunca do nome. `fade(ms)` é a
  função Fade da API: sempre um Fade, como no vMix.

### Telas (`qml/`)

- Configurações › Transições (`TransitionsPage`): os 4 botões em cima (`TransitionTile`, o mesmo
  do painel) e o editor do escolhido embaixo (`TransitionKindChoice` + `TransitionSpecFields`, com
  `StingerFields` e `TransitionFileField`). Toda edição passa por `App.transitions.setField(botão,
  campo, valor)`; os campos são os de `TransitionEdit` (`src/core`), o mesmo vocabulário da
  transição do input.
- Painel (`TransitionPanel`): nome e duração de cada botão ("auto" no Stinger, "sem vídeo" ou
  "vídeo sumiu" em amarelo); engrenagem e botão direito abrem Configurações › Transições.
  `App.switcher.quickPlayTransition` diz a transição que o Quick Play usaria (a própria do input
  em preview ou o botão 1); hoje nenhuma tela a lê.
- Propriedades do input › Geral › "Transição ao entrar" (`InputTransitionField`): "Padrão" ou um
  tipo com os mesmos campos. O QML só guarda no rascunho o que `App.transitions.editOwn` devolve
  (escolher um tipo parte do primeiro botão desse tipo) e mostra `describeOwn`.

### Contrato do motor (`Engine.h`)

- `startTransition(spec)`: anima de preview para program com a spec já passada pelo `forAir`
  (nunca um Stinger sem vídeo). Fim pelo `transitionFinished`; com Stinger, a duração efetiva
  vem do vídeo, não de `spec.durationMs`.
- `setTransitionPosition(spec, posição)`: T-bar (0..1), a mesma spec do começo ao fim do gesto.
- `transitionFallback(motivo)`: o motor não conseguiu executar a pedida (ex.: a libobs não abriu
  o vídeo do stinger) e fez Fade com `spec.durationMs`. Nunca tela preta. O App mostra como aviso.
- `preloadStingers(lista)`: abre em segundo plano os stingers do preset (lista do
  `StingerPreload`) e solta os que saíram dela; não muda nada no ar.
- `SimulatedEngine` anima por `spec.durationMs`; `tests/FakeEngine.h` registra as specs
  (`startedTransitions`, `manualSpecs`) e simula o fallback (`fallbackReason`).

### Na libobs (`src/obs`)

- `ObsTransitionSet` dá a fonte da libobs de cada spec, já configurada: Cut `cut_transition`,
  Fade `fade_transition`, Merge `fourclip_merge_transition`, Wipe `wipe_transition` (luma wipe) e
  Stinger `obs_stinger_transition` (uma por vídeo e ponto de corte, `ObsStinger`, guardadas pelo `ObsStingerCache`). Tipo que a
  libobs não tem vira Fade. Uma transição não tem mixagens próprias (a libobs ignora
  `obs_source_set_audio_mixers` em fonte sem `OBS_SOURCE_AUDIO`): o som sai nas mixagens das
  fontes de dentro. As cenas dos inputs só têm o Master, e o `ObsStinger` põe só o Master no
  vídeo do stinger e na trilha: nada do stinger vai aos buses
  A–E. O fim (`transition_stop`) de qualquer uma chega ao `ObsEngine` pelo `ObsTransitionSet`.
- `ObsProgramBus` (canal 0) troca a transição ativa por `activate`: a nova começa mostrando o que
  já está no ar (`obs_transition_set`) e só então entra no canal, sem piscar. Canal 6: a trilha do
  stinger.
- **Merge** (`ObsMergeTransition`): transição própria do 4clip (`obs_register_source`, tipo
  transição), dissolução aditiva num shader curto (sem `.effect` para empacotar): a nova imagem
  chega inteira na metade e a antiga só sai depois, então o meio é a soma das duas. Por quê: o
  Merge do vMix funde elementos parecidos das duas imagens (pede saber das camadas) e nada do
  obs-transitions (luma wipe, fade_to_color, slide, swipe) se parece com isso; a dissolução
  aditiva é o efeito de mesa de corte mais próximo e fica visivelmente diferente do Fade. O som
  cruza como no Fade.
- **Wipe**: luma wipe com `linear-h.png`/`linear-v.png` e `luma_invert` (Left = entra pela
  esquerda, Right pela direita, Up por cima, Down por baixo). Um `wipe_transition` por direção,
  configurado ao criar: a libobs aplica o update de fonte com vídeo só no quadro seguinte, e um
  update na hora de rodar faria o primeiro quadro sair na direção anterior.
- **Stinger** (`ObsStinger`): `path` e ponto de corte sempre em ms (`tp_type` 0), e o stinger
  **nunca** recebe `obs_source_update` depois de criado. Cada update recria o `ffmpeg_source`
  interno na thread de vídeo da libobs (e libera o antigo lá), enquanto o 4clip lê esse filho na
  thread do Qt (duração aberta, mixagens): com update, ele poderia ler uma fonte já liberada.
  Por isso o `ObsStingerCache` (dentro do `ObsTransitionSet`) guarda um stinger por vídeo **e**
  ponto de corte (até 10: os 8 da pré-carga e 2 vagas para o uso fora dela). A
  duração para o corte em % vem antes, de `ObsVideoDurations`: um `ffmpeg_source` só para ler a
  duração, uma vez por arquivo (enquanto ele não muda no disco, por data e tamanho). Arquivo que
  não abre fica marcado como falho até mudar: o próximo aperto cai para Fade na hora, sem deixar
  o switcher ocupado esperando de novo. O filho do stinger é lido com referência própria
  (`obs_source_get_ref` dentro do `obs_source_enum_full_tree`). `prepare` diz Opening até o
  vídeo do stinger abrir, e o `ObsEngine` (`ObsEngineTransitions.cpp`) espera por ele a cada
  10 ms antes de chamar `obs_transition_start`. Sem pré-carga, a primeira vez de um vídeo
  atrasaria alguns quadros; por isso os stingers do preset são abertos antes (ver
  "Pré-carga dos stingers" abaixo). Duração efetiva = a do vídeo + 250 ms de folga do próprio
  obs-transitions (duração fixa da libobs; o fim chega pelo `transitionFinished`).
- **Pré-carga dos stingers**: o `StingerPreload` (controlador) decide a lista: os stingers dos
  botões e das transições próprias dos inputs, nessa ordem, sem repetidos e só os que rodariam
  como Stinger (`PlayableTransition`: com vídeo existente). Refaz ao abrir o preset e ao editar
  um botão ou a transição de um input (mudanças juntadas por 300 ms; só envia se a lista mudou;
  tempo de mídia e sinal não contam) e manda `Engine::preloadStingers`. O `ObsStingerCache`
  guarda até 8 da lista (um por vídeo e ponto de corte; a trilha não muda o que abrir) e abre cada
  um pelo mesmo caminho do uso (cache por caminho e corte, duração de `ObsVideoDurations`, arquivo
  ilegível lembrado como falho), no máximo 2 ao mesmo tempo: abrir tudo junto, com os inputs do
  preset abrindo também, faria um disco lento estourar o prazo de 3 s e o arquivo bom ficaria
  marcado como falho o evento todo. O `ObsEngine` confere a cada 50 ms quem já abriu, sem travar
  a interface nem o vídeo (a libobs abre nas threads dela). Uma lista nova solta na hora o que
  ela não usa (e fecha a medição de duração dos vídeos dela que ainda abriam); o que está no ar
  ou é o da transição em curso/à espera sai no fim da transição seguinte. Um stinger aberto no
  uso fora da lista (o nono de um preset, um vídeo que apareceu depois) fica guardado como antes
  e sai só pelo limite; a troca por espaço (`evictIdleStinger`) nunca tira o que está no ar ou em
  uso e, com as 2 vagas a mais, nunca tira um da lista. `SimulatedEngine` só registra;
  `FakeEngine` guarda as listas (`stingerPreloads`). Testes: `tst_stingerpreload` e
  `tst_obstransitions` (o pré-carregado começa na hora; um vídeo novo espera; a lista nova solta
  o antigo; um stinger fora da lista continua guardado; com a lista cheia, o nono não despeja
  nenhum da lista).
- Queda para Fade (`Engine::transitionFallback`): arquivo que não existe na hora, ou que não abre
  em `ObsStinger::OpenTimeoutMs` (3 s na primeira vez; corrompido, formato sem suporte). O
  `SwitcherController` ouve o sinal e passa a informar Fade (`activeTransition`, webhook).
- Som do stinger: o som do vídeo entra no som da transição (Master). A trilha à parte é um
  `ffmpeg_source` privado (só Master) dentro de uma cena privada com o item em escala 0 (o
  `ffmpeg_source` desenha a capa de um MP3/M4A ou o vídeo de um arquivo de vídeo, e o canal 6
  fica por cima do program e do FTB): a cena entra no canal 6 ao começar o stinger (ou a trilha
  recomeça, se já está nele); um stinger sem trilha tira a anterior do canal.
- T-bar: `setManual` com a fonte de `ObsTransitionSet::manual`. O Stinger na T-bar vira Fade: o
  vídeo dele toca no próprio ritmo e não acompanha a barra (o OBS Studio também desliga a T-bar
  com stinger).
- Teste: `tests/tst_obstransitions` (build com libobs) gera com o ffmpeg um vídeo ProRes 4444 com alfa
  e confere direção do Wipe, Merge, corte no ponto do stinger, duração do vídeo, som só no
  Master, a trilha com imagem que não aparece e a queda para Fade (arquivo sumido e arquivo
  ilegível, que da segunda vez cai na hora). Sem ffmpeg, os casos de stinger pulam.

### Integrações

- Atalhos (`Shortcut::Action::Transition`): guardam o nome do botão; o `ShortcutRunner` roda pelo
  `SwitcherController::runTransition` e não consome a tecla se nenhum botão tem esse nome. Nomes
  antigos ("Stinger") continuam valendo pelo `indexNamed`.
- API (`src/api`): `Transition` por nome no `ApiFunctions`; `ApiTransitionFunctions` registra
  `Transition1..4`, `Stinger1..4`, `SetTransitionEffect1..4` e `SetTransitionDuration1..4` (vMix),
  todas com a permissão Inputs; rodar vai pelo mesmo caminho do `Transition`, configurar pelo
  `TransitionsController`. `ApiTransitionState` dá o `transitions` do state e do evento de mesmo
  nome. As duas partes dependem de `ApiTargets::transitions` (opcional).
- obs-websocket: `ObsWsTransitionRequests` (transições do OBS = os 4 botões; a atual = o botão 1;
  `SetCurrentSceneTransition` troca o pedido de lugar com o botão 1). `ObsWsNames::transitions`
  dá o uuid pelo nome do botão. `ObsWsEvents` traduz o evento `transitions` do `ApiState` em
  `CurrentSceneTransitionChanged` e `CurrentSceneTransitionDurationChanged`, só para o botão 1.
- Webhooks: `input.program` leva `transition` (o tipo, valores fixos), `transition_name` (o nome
  do botão) e `duration_ms`, do `lastTransition`/`lastTransitionSpec` (o tipo que foi ao ar).

## Atalhos de teclado e controladores MIDI

Uso para o operador: [ATALHOS.md](ATALHOS.md).

- `Shortcut` (core): entrada → função, número (posição na grade ou canal), input e transição. A
  entrada é uma tecla em texto portável do `QKeySequence` ("Ctrl+1", "Space") ou um gatilho MIDI
  ("midi:note:1:60:APC mini mk2", `MidiMessage::toTrigger`), no mesmo campo `keys`: gravação,
  conflito, escopo e a prioridade do preset valem igual para os dois, sem caminho paralelo. Os
  padrões estão em `Shortcut::defaults()`.
- Link `fourclip://open?preset=<nome>` ([API.md](API.md), "Abrir o 4clip por link"): o esquema é
  registrado no `Info.plist` (`CFBundleURLTypes`) e o macOS entrega o link como `QFileOpenEvent`.
  `IncomingLinks` (app, criado no `main.cpp` antes do motor) junta os caminhos de chegada;
  o `OpenUrlEventFilter` dele guarda os links até a
  interface existir e os passa ao `PresetLinkController` (o `fourclip://signin` vai antes ao
  `LicenseController`, veja "Assinatura"). `OpenLink` (core) valida a URL, que vem
  de fora: só `fourclip://open` e `fourclip://show`, tamanho limitado, nome sem caracteres de controle e usado apenas para
  comparar com os nomes dos presets recentes (nunca como caminho). O controlador decide: preset
  conhecido abre pelo mesmo `PresetsController::openPreset` da tela de presets; o que já está
  aberto não é recarregado; nome ausente ou desconhecido pede a tela de presets; com algo no ar
  (`OnAirWatch`) o preset não é trocado e sai um aviso; `fourclip://show` só traz a janela. O QML (`PresetLinkConnections.qml`) só traz a janela para
  frente e abre/fecha a tela de presets pelos sinais.
  Windows e Linux: o sistema inicia outro processo com o link como argumento. `LinkRelay` (app)
  acha o link nos argumentos e o entrega por socket local (`QLocalServer`, só deste usuário, uma
  linha por conexão, tamanho limitado) ao 4clip que já escuta; o segundo processo sai antes de
  criar motor ou janela. Sem ninguém escutando, o próprio processo abre o link. O registro do
  esquema fica em `UrlSchemeRegistration` (platform): no Windows grava em
  `HKCU\Software\Classes\fourclip` ao iniciar; no Linux é o `MimeType` do `.desktop`. O código do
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
  para a principal. `NullMidiInput` nas outras plataformas, nos testes e com `FOURCLIP_NO_DEVICES`.
  O aparelho é identificado pelo nome (`kMIDIPropertyName` do device), que sobrevive a reconexões.
- `MidiPressDetector` (core): quais bytes contam como "apertou o pad" — nota ligada com velocidade
  > 0 e CC que passa da metade (< 64 → ≥ 64), para fader ou knob não disparar a cada passo.
- `MidiController` (`App.midi`): liga a porta ao `ShortcutController::handleMidi` (executa ou
  grava, igual a uma tecla; vale com o 4clip em segundo plano, mas não com diálogo aberto) e
  lista os aparelhos para a seção "Controladores detectados" (conectados e os desligados que
  ainda têm atalhos). Stream Deck e X-keys (HID) ficam para a etapa 5, desligados na tela.

## Input Stream (SRT, RTMP, HLS)

Recebe vídeo e som pela rede: SRT (caller ou listener), RTMP/RTMPS, HLS (.m3u8), RTSP, RIST e
UDP. O NDI é outro tipo do trilho (ver "Input NDI no Adicionar input").

- Domínio (`src/core`): `InputKind::Stream` (no fim do enum; o NDI continua `Network`, nome
  gravado nos presets antigos). `StreamSource` lê e grava `Input::settings` (`url`, `srtMode`,
  `latencyMs`, `reconnect`, `retrySec` (2, 5, 10 ou 30 s), `buffering`, `receiveAudio`,
  `secretId`); ao ler, latência e intervalo fora dos limites voltam aos limites, `receiveAudio`
  ausente (preset antigo) fica ligado, e um endereço colado inteiro (`setPastedUrl`) escolhe o
  modo do SRT (o parâmetro `mode=listener|caller` decide quando existe; senão, com servidor =
  caller e sem servidor ou 0.0.0.0 = listener). `StreamUrl` valida (esquema conhecido, porta do SRT, caller com servidor, latência
  de 20 a 8000 ms, senha de 10 a 79 bytes em UTF-8, como o libsrt mede, e nunca dentro do
  endereço), dá o nome do protocolo, o detalhe do cartão ("SRT · recebe na porta 9000"), a porta
  UDP local em que o input escuta (SRT listener, `udp://@:porta` e `rist://@:porta`: dois inputs
  não abrem a mesma, e um input novo começa na primeira livre a partir de 9000) e o endereço sem
  segredos para log (`redacted`; `redactAll` passa o log da libobs e do FFmpeg, que escrevem o
  endereço inteiro ao falhar). `SrtAddress` edita o endereço pelo formulário (servidor, porta,
  modo, Stream ID, "Escutar em" com `listenHostOf`/`withListenHost`) sem perder os outros
  parâmetros. "Escutar em": o host do endereço do SRT listener (`srt://192.168.0.10:9000`; vazio
  ou 0.0.0.0 = todas as interfaces, `SrtAddress::isAnyInterface`, a única regra do curinga), lido
  por `StreamUrl::listenerHost` (que chama `SrtAddress::listenHostOf`); o cartão mostra
  "SRT · recebe em 192.168.0.10, porta 9000". Duas interfaces diferentes não dividem a porta
  (`portTakenBy` continua só pela porta). `StreamPlayback::from(Input)` monta o que o
  motor recebe: o endereço do SRT com `mode` e `latency` (em microssegundos, como o libsrt do
  FFmpeg pede), `input_format` mpegts para SRT/RIST/UDP, `ffmpeg_options` com a senha
  (`passphrase=…`, escapada para o `av_get_token`; o endereço aparece em logs da libobs, as
  opções não, com `log_changes` desligado) e um tempo limite de leitura de 10 s nos protocolos
  sobre TCP (`rw_timeout` no RTMP e HTTP/HLS, `timeout` no RTSP: sem ele, uma conexão que some
  sem aviso deixaria a fonte parada para sempre), espera entre tentativas (`retrySec`), buffer
  (1 ou 4 MB) e `stopsWhenLost` ("reconectar sozinho" desligado). Empacotar mídias e Localizar
  não se aplicam (não há arquivo).
- "Receber o áudio do stream" (`receiveAudio`, ligado por padrão): desligado, a fonte fica muda
  sem reconectar. `StreamSource::connectionSettings` tira a chave do que decide refazer a fonte
  (`InputsController::affectsSource`, `DraftPreview::sameSource`); só ele mudando,
  `applyInPlace` chama `Engine::setInputStreamAudio`. No ObsEngine é `obs_source_set_muted` pela
  `ObsInputScenes::applyMute` (`Entry::silentStream`, somado ao mudo do input); a fonte criada
  ou refeita já nasce assim (`fillScene`). O mudo da libobs vem depois dos filtros: o contador de
  sinal continua vendo o som (um stream só de áudio, calado, segue RECEBENDO). O "Audio On/Off"
  do vMix continua sendo o mudo do input.
- "Reconectar sozinho" desligado: até o primeiro quadro a fonte continua tentando (o outro lado
  ainda não começou, ou a porta ainda está sendo solta); depois de cair (Lost), o motor tira o
  endereço da fonte (`ObsStreamSource::stopIfManual`) e ela para de tentar até "Reconectar".
- Senha: nunca no preset nem no QML. O rascunho leva `passphrase` só quando o operador digita;
  `fromInput` devolve só `hasPassphrase`. `InputSecrets` (src/controllers, pelo
  `InputsController`) dá um `secretId` ao input e grava no `SecretStore`
  (`inputs/<secretId>/passphrase`) só quando a senha mudou no rascunho (uma senha que não pôde
  ser lida do Keychain chega vazia e não apaga a guardada; editar mantém o `secretId`);
  `AppController::openProject` lê de volta para `Input::secret` (só em memória). Duplicar dá
  outra chave com a mesma senha; "Salvar como" também (`InputSecrets::fork`, pelo
  `PresetsController::setBeforeSaveAs`: os dois presets não dividem a senha); remover não apaga
  (o preset salvo ainda pode trazer o input).
- Sinal: `Engine::inputSignalChanged(input, InputSignal)` (Connecting, Live, Lost, PortInUse,
  AddressMissing; o
  rascunho usa `DraftThumbnailKey`). `InputSignalWatch` leva ao papel `signalState` do
  `InputModel` e decide "caiu" (de Live para Lost), "voltou" (Live depois de cair, com o tempo
  fora) e "falhou" (entrou num estado com motivo, `InputSignal::reason`; uma vez por falha:
  "Reconectar" com a porta ainda tomada não repete, só uma falha depois de Live), que viram os webhooks
  `input.signal_lost`/`input.signal_restored`/`input.signal_failed` (`InputSignalWebhookEvents`).
  A API mostra `signal` (`InputSignal::key`; as falhas dividem `failed`) e `reason` nos inputs
  `stream` do `state` (evento `inputs`; `port_in_use` ou `address_missing`, e o webhook de falha
  leva `address` quando o listener escuta numa interface só). `DraftPreviewController` expõe o sinal da prévia
  (`signalState`). Cartão, prévia do "Adicionar input" e propriedades usam o `InputSignalBadge`
  (PORTA EM USO e REDE AUSENTE em vermelho); as propriedades (`StreamSignalStatus`) dizem a porta e têm
  "Reconectar". Multiview e tally não mostram o sinal.
- Porta ocupada (PortInUse): um input que escuta (SRT listener, `udp://@`, `rist://@`;
  `StreamUrl::listenerPort`) numa porta UDP que outro programa já tem ficaria "Conectando" para
  sempre (o FFmpeg tenta abrir e falha calado). `ListenerPortProbe::check(host, porta)` tenta
  abrir a porta (no endereço de "Escutar em", ou em todas as interfaces; sem compartilhar)
  **antes** de o 4clip abri-la e diz Free, InUse ou AddressMissing (o endereço não é deste
  computador: preset de outra máquina, Wi-Fi que trocou de IP; `inUse(porta)` é o atalho para
  todas as interfaces; "localhost" vale 127.0.0.1 e outro nome dá Free, porque só o libsrt o
  resolve e a conferência não consulta DNS). `ListenerPortProbe::signalOf` é a única tradução do
  estado para o sinal, nos dois motores: com a fonte do 4clip
  aberta a porta também está ocupada, então a checagem nunca roda com ela. A fonte nasce parada,
  com o endereço guardado (`ObsStreamSource::waitsForPort`), e `ObsStreamSignals` confere a cada
  `ListenerPortProbe::RetryMs` (2 s): livre, liga a fonte (`startIfListenable`, com porta e
  endereço guardados em `fourclip_listen_port`/`fourclip_listen_host`) e segue como Connecting; ainda
  ocupada, PortInUse; endereço ausente, AddressMissing (só ao criar ou refazer a fonte: uma rede
  que some com a fonte já aberta só faz o sinal cair). A primeira espera fica em Connecting: a fonte anterior do
  próprio input ("Reconectar", troca de porta) pode levar um instante para soltar a porta, e isso
  não é outro programa. Dois inputs do 4clip nunca escutam na mesma porta (`portTakenBy`) e a
  prévia de um listener cuja porta é de um input usa a fonte dele (`DraftPreview`), então o
  próprio 4clip não causa falso positivo. A porta sugerida para um listener novo ou uma cópia
  (`InputsController::freeListenerPort`) pula também a que outro programa já ocupa, e a prévia
  do "Adicionar input" explica o selo PORTA EM USO.
- libobs: `ObsStreamSource` cria uma `ffmpeg_source` com `is_local_file=false`, `input`,
  `input_format`, `ffmpeg_options`, `reconnect_delay_sec`, `buffering_mb`, `hw_decode` (a
  preferência de VideoProcessing; trocar refaz os Stream), `close_when_inactive=false`,
  `restart_on_activate=false`, `clear_on_media_end=true` e `log_changes=false`, com fundo preto.
  Endereço que não abre (preset editado à mão) vira placeholder. O sinal é medido por um filtro
  privado (`ObsSignalProbe`, `fourclip_signal_probe`) que conta quadros de vídeo e blocos de som
  (sinal = imagem ou som); `ObsStreamSignals` lê os contadores junto com as mídias (250 ms) e o
  `SignalTracker` (domínio) decide: nada ainda = Connecting, quadro ou som novo = Live, 3 s sem
  nada depois de ter tido = Lost. A prévia do rascunho não recomeça o stream (abriria a porta de
  novo). "Reconectar" refaz a fonte (`updateInput`). A libobs destrói fontes numa thread própria:
  ao refazer, remover um input, trocar a prévia ou trocar de projeto, o stream antigo fecha a
  porta antes de o novo abrir, senão um listener na mesma porta falharia (ver "Fontes que
  seguram algo exclusivo" em "Motor: sinais e threads").
- Simulado: `SimulatedSignals` (caller conecta em 1,2 s; listener em 4 s; servidor terminado
  em `.invalid` conecta e cai, para as capturas; porta de escuta ocupada de verdade por outro
  programa: o mesmo contrato do ObsEngine, Connecting e PortInUse se continuar ocupada na
  conferência seguinte, e tenta de novo a cada 2 s; "Escutar em" num endereço que não é deste
  computador, o mesmo com AddressMissing; cada fonte nova avisa o primeiro estado).
- Testes: `tst_portinuse` (FakeEngine: modelo, "falhou" uma vez por falha, webhook, API, a
  checagem da porta e do endereço, a porta sugerida, o motor simulado voltando sozinho, o
  endereço ausente e a prévia refeita) e `tst_obsstream` (libobs: porta ocupada por um
  `QUdpSocket`, em todas as interfaces ou no mesmo endereço, vira PortInUse e, solta, recebe;
  "Reconectar" seguido não acusa a própria porta; endereço TEST-NET vira AddressMissing; áudio
  desligado cala a mesma fonte sem reconectar, e a fonte criada sem áudio já nasce muda).
- Telas: `StreamForm` (abas SRT e "RTMP, HLS ou outro endereço", buffer, reconectar,
  `StreamRetryChoice`, "Receber o áudio do stream" nas duas abas), `StreamSrtFields`
  (listener/caller, servidor ou `StreamListenAddressField` ("Escutar em": todas as interfaces
  ou uma rede, com a salva que sumiu marcada "não encontrada") e porta, Stream ID,
  latência com os limites do domínio, `StreamPassphraseField`, `StreamSenderAddress` com o
  endereço para o OBS/Larix de quem envia em cada rede ligada, ou só na de "Escutar em", a rede
  local primeiro, sem VPN nem link-local, pelo `StreamUrls`, singleton QML), `StreamUrlFields`,
  `StreamSignalStatus` (propriedades:
  sinal, porta em uso ou endereço ausente e "Reconectar"), `InputSignalBadge` no cartão
  (`InputCardBadges`) e na prévia.
- Redes deste computador: `LocalNetworks` (src/controllers) lê as interfaces (`current`, com o
  nome de Ajustes › Rede, "Wi-Fi"/"Ethernet", por `platform/NetworkInterfaceName`) e monta, em
  funções puras, a lista para quem envia (`rank`), as opções de "Escutar em" (`listenChoices`) e
  o que quem envia vê com uma rede escolhida (`forListenHost`). "Endereço deste computador" é um
  só critério (`isOwnHost`: qualquer interface, também loopback e VPN, ou um nome), o mesmo do
  motor: a lista só marca "não encontrada" o que o motor acusaria como AddressMissing. Teste:
  `tst_localnetworks`.
- Testes: `tst_streaminput` (domínio, preset), `tst_inputsignals` (watch, cofre, webhooks, API)
  e `tst_obsstream` (libobs, só 127.0.0.1: o program sai por uma `ffmpeg_output` MPEG-TS/SRT e
  volta por um input Stream em caller e em listener, com senha; queda e volta; senha errada).

## Painel de propriedades

As abas Imagem, Posição, Áudio e Camadas ficam no `Input` (`ImageAdjust`, `Placement`,
`InputAudio`, `InputLayer`) e chegam ao motor por comandos próprios (`setInputImage`,
`setInputPlacement`, `setInputAudio`, `setInputLayers`): mudar uma aba não recria a fonte, então
uma câmera no ar não pisca. Só configuração da fonte e texto passam por `updateInput`. O mudo do
input (♪ do cartão, `Input::muted`) tem um caminho só: `InputsController::toggleMute` inverte o
mudo no modelo e manda `setInputMuted` ao motor. O painel não edita o mudo: `update` mantém o do
input, então um rascunho tirado antes do ♪ (painel aberto) não o desfaz. Na libobs
(`ObsInputScenes::applyMute`, único dono do mudo das fontes) cala todas as fontes com som do
input, inclusive a página web de plugin; a página do Navegador ou do plugin fica muda também sem
"Áudio da página". O mudo salvo no preset (`muted`) passou a valer no motor ao abrir (antes só o
cartão mostrava "×" e o som saía): um preset salvo com o ♪ ligado abre em silêncio, como o
cartão sempre indicou. No projeto de demonstração a "Vinheta de abertura" vem muda de propósito
(o cartão do mockup mostra o mudo).
Equalizador da aba Áudio: 3 bandas (graves, médios, agudos, -20 a +20 dB; `InputAudio::equalizer`,
`eqLowDb`, `eqMidDb`, `eqHighDb`), no `basic_eq_filter` da libobs. O mockup pede "10 bandas", mas
a libobs não tem filtro de 10 bandas; um próprio (ou VST) fica para depois. Preset antigo sem as
chaves: desligado e plano. `ObsAudioFilters` mantém a cadeia sempre gate → equalizador →
compressor (a libobs passa o som do último índice de filtro para o primeiro; o filtro novo é
posto no lugar com `obs_source_filter_set_index`) e só chama `obs_source_update` quando os
valores mudaram. "Solo nos fones" está em "Buses, roteamento e saídas de áudio".
Enquadramento (topo da aba Posição, como o "Input Settings" do vMix): Câmera, Tela, Vídeo e
Stream guardam `settings["frameFit"]` (`core/FrameFit`: `fit` Ajustar, `fill` Preencher,
`stretch` Esticar, `original` Tamanho original; ausente ou desconhecido = Ajustar). Não recria a
fonte: `InputsController::affectsSource` ignora a chave (`FrameFits::sourceSettings`) e
`applyInPlace` manda `Engine::setInputFrameFit`. Na libobs a fábrica marca a camada da fonte com
`LayerFit::Frame` (fundo preto `Fill` por baixo) e `ObsFrameFit` aplica o modo no item dela na
cena conteúdo (`ObsInputScenes::Entry::frameItem`): Ajustar = `SCALE_INNER` no quadro todo, sem
margem; Preencher = `SCALE_OUTER` com `bounds_crop`; Esticar = `STRETCH`; Tamanho original =
sem caixa, escala 1, centralizado. O zoom da aba vale por cima (item do conteúdo). Antes a
fonte ia com `LayerFit::Contain` (margem segura de 8% pensada para texto) e saía com moldura
preta nos quatro lados; projetos antigos abrem agora sem ela. Imagem continua com o próprio
`settings["fit"]` (contain | fill | corner).
Modelo do input Título (`SlideContent::layout`, `core/SlideLayout`): `FullScreen` (fundo opaco no
quadro todo, texto no meio) ou `LowerThird` (faixa embaixo à esquerda, `SlideLayouts::LowerThirdBand`
= 5% de margem, 50% × 16% do quadro; o resto transparente, para ir como overlay por cima da câmera).
Vai ao preset em `slide.layout` ("fullScreen" | "lowerThird") e ao rascunho/QML em `slideLayout`
(papel `slideLayout` do `InputModel`). Presets sem o campo: tela cheia, menos os títulos com detalhe
terminado em "lower third" (os que os modelos criavam). `TemplateParts::lowerThird` e o Título novo
(`InputsController::newDraft`) já saem como lower third; o detalhe da grade acompanha
("Título · lower third"). Mudar o modelo recria a fonte (`SlideContent` entra no
`affectsSource`). Na libobs, `ObsSourceFactory::lowerThirdLayers` monta uma cor sólida
`LayerFit::AreaFill` na faixa e os textos `LayerFit::AreaText` (título na metade de cima, texto
na de baixo; só encolhem se não couberem), posicionados por `ObsLayout::fitIntoArea` (`ObsLayerFit` traduz cada `LayerFit` em posição no item). No motor
simulado o `VideoView` desenha a mesma faixa (`layered` sem fundo quando vai por cima do program,
no `ProgramComposite`) e o `SimulatedDraftFrame` a prévia. Modelos HTML, aparência e animação
(mockup AddTitle) ficam para a etapa seguinte (`SlideLayoutChoice`, botão desligado).
Resolução da câmera ("Formato do vídeo" no formulário da câmera, mockup AddCamera):
`settings["resolution"]` (`core/CameraResolution`: `auto` ou `3840x2160`, `1920x1080`,
`1280x720`, `640x480`). Mudar recria a fonte (a câmera reabre). A lista mostra só as que o
aparelho aceita (`Engine::cameraResolutions` → `MacDevices::cameraResolutions`, que pergunta
`supportsAVCaptureSessionPreset:`; no `ObsEngine` a resposta vem guardada da última leitura das
câmeras, ver "Câmeras do sistema" abaixo), e a fábrica confere de novo com
`CameraResolution::effective`: preset de outro computador cuja câmera não aceita a resolução
abre na automática (o plugin recusaria o preset e a câmera ficaria preta). Automática não grava
nada: vale o preset High do plugin; o que vai ao `obs_data` mora em
`ObsCameraTypes::applyResolution` (testado em `tst_obssourcerelease`). A tela mostra a resolução
que vale (`InputsController::effectiveResolution`) e avisa quando a gravada não é aceita; trocar
de câmera no formulário volta o rascunho à automática se a nova não aceita a escolhida, e
`affectsSource` compara a resolução efetiva (trocar uma recusada por "Automática" não reabre a
câmera). Quadros por segundo e formato de pixel do mockup ficam desabilitados (etapa futura:
formato manual com `use_preset` desligado). Pendente de conferir com câmera física: dois inputs
do mesmo aparelho com resoluções diferentes (o formato ativo do AVFoundation é do aparelho; abrir
o segundo pode mudar o primeiro no ar). A Imagem usa "Esticar" para o seu `fill` (estica), o
mesmo vocabulário do enquadramento e do mockup AddImage.
Gatilhos (`Trigger`) não vão ao motor: o `TriggerController` observa o program e age pelos
controladores de overlay e de saídas. Ao remover um input, `InputsController` tira dos outros
as camadas e os gatilhos que o usavam.

## Câmeras do sistema (lista e leitura em segundo plano)

No Windows, cada `obs_get_source_properties("dshow_input")` enumera o DirectShow inteiro (abre
cada aparelho, lê os formatos, procura o áudio de cada placa e enumera as entradas de áudio):
centenas de ms com placas HDMI→USB. Antes, abrir o "Adicionar input" e escolher uma câmera
faziam isso de três a cinco vezes na thread da interface (lista, resolução efetiva, lista de
resoluções e, na prévia, a fábrica criando a câmera).

- `Engine::scanCameras()` pede a leitura; a lista chega por `Engine::camerasScanned` (fila do
  Qt). O padrão do `Engine` lê `devices(Camera)` na fila (motor simulado e testes).
- `ObsCameraScan` (src/obs, peça do `ObsEngine`) roda `PlatformDevices::scanCameras` num
  `QtConcurrent::run`: uma enumeração só para a lista e as resoluções de todas as câmeras. No
  Windows a thread inicia o próprio COM (`CoInitializeEx`, sem ele o DirectShow lista vazio); no
  macOS usa um `@autoreleasepool`. No Linux a lista vem direto do V4L2 (`/sys/class/video4linux`
  e `VIDIOC_QUERYCAP`, com o mesmo valor `/dev/videoN` e o nome "placa (barramento)" do plugin):
  as propriedades do linux-v4l2 sem uma fonte leem as configurações de uma fonte nula e derrubam
  o processo, o que a leitura ao iniciar passou a fazer em toda abertura. Uma leitura por vez (pedido no meio vira outra depois, e só a
  mais nova é entregue). Guarda as resoluções de cada câmera: `ObsEngine::cameraResolutions` e a
  `ObsSourceFactory` (`setCameraResolutions`) respondem dali; câmera que a leitura não viu é
  perguntada ao sistema uma vez e guardada; `default` sempre pergunta. O destrutor espera a
  leitura em andamento, e a peça sai antes do runtime (`obs_shutdown`) e depois da fábrica.
- `CameraCatalog` (filho do `InputsController`, `App.inputLibrary.cameras`; teste em
  `tst_cameracatalog`) guarda a última lista: `devices` ([{id, name}]) e `scanned` (até a
  primeira leitura, lista vazia não quer dizer "nenhuma câmera"; o formulário diz "Procurando
  câmeras…"). O App pede a primeira leitura ao iniciar e o diálogo pede outra a cada abertura
  (`openForNew`): uma placa ligada depois aparece sem reiniciar. Antes o `DeviceForm` lia a lista
  uma vez ao nascer, e o formulário continua vivo entre aberturas no mesmo tipo: a lista ficava
  velha. `changed` só sai quando a lista ou `scanned` mudam (ou o idioma).
- Aparelhos do mesmo modelo têm o mesmo nome no sistema (duas placas aparecem como "USB Video").
  O id é o do plugin e já os diferencia (no Windows, "nome:caminho do aparelho" codificado pelo
  win-dshow; no macOS, o `uniqueID`): o preset grava esse id, igual às versões anteriores. Só o
  nome mostrado ganha número a partir do segundo (`core/DeviceLabels`: "USB Video (2)", traduzido;
  o número pula nome que já existe), e o detalhe do cartão leva o nome numerado.
- O formulário escolhe sozinho a primeira câmera que nenhum input do projeto usa
  (`InputsController::freeCamera` → `CameraCatalog::firstFree`; `default`, a câmera padrão dos
  modelos, ocupa a primeira da lista). Com a placa A já no ar, o diálogo abre na B, em vez de
  abrir na A (que mostrava a miniatura do input, `Sharing`). O `DeviceForm` refaz a escolha quando
  a lista chega e quando o rascunho é trocado (diálogo aberto de novo no mesmo tipo).
- O tour pergunta pela lista guardada (`TourCameras`): antes da primeira leitura conta como
  ligada, e cada `changed` refaz a pergunta (`TourController::refreshCameras`).
- Telas (`devices(Screen)`) continuam lidas na hora: o win-capture e o CoreGraphics respondem
  rápido.
- Ainda na thread da interface: trocar a câmera da prévia (ou fechar o diálogo) espera a câmera
  antiga parar (`ObsSourceRelease`, custo aceito acima) e uma câmera `default` (modelos) é
  resolvida pela lista do sistema na hora (`PlatformDevices::defaultCameraId`). Pendente de
  conferir num Windows com duas placas iguais: as duas na lista, as duas abrindo ao mesmo tempo e
  o tempo da leitura (o log mostra nome e id de cada câmera lida).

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
  regra do Adicionar, sem a do nome), tipo sem prévia (plugin que não a oferece) ou motor sem
  `supportsDraftPreview`, solta a fonte na hora e não cria outra; `clear` e o destrutor soltam.
- Plugins (Hinário): o plugin desenha o quadro do rascunho (`FourclipPlugin::showDraft`, só tipo com
  `InputType::draftPreview`; quadro por `PluginHost::setDraftFrame`, agora ou depois, e de novo
  quando muda) e o controlador o manda ao motor como imagem (`DraftPreview::frameSource`). O
  pedido passa pela interface `PluginDrafts` (`setPluginDrafts`), implementada por
  `PluginDraftRequests` no `PluginRegistry`: um pedido por vez, id novo a cada rascunho, quadro
  antigo ou de outro plugin ignorado. Do lado do controlador, o protocolo (pedir, cancelar,
  receber quadros, pedido encerrado) fica em `PluginDraftFeed`, filho dele como o
  `DraftMediaTransport`. Enquanto o plugin acompanha o mesmo rascunho, digitar o nome ou trocar
  a aba não refaz o pedido; mudar a fonte (o `state` do formulário) cancela (`clearDraft`) e pede
  de novo depois do debounce, com o quadro anterior do plugin na tela até lá. Fonte de outro tipo
  (câmera, stream) sai na hora do pedido, com o sinal e a mídia dela: o plugin pode demorar (rede).
  Até o primeiro quadro: Pending; quadro vazio: Empty ("Nada para mostrar ainda. Escolha ao lado o que o input vai mostrar; se já escolheu, confira a internet."); plugin sem prévia, que recusa ou que é desativado com o diálogo aberto:
  Unsupported, com o aviso de que a imagem aparece no cartão (`DraftPreview.qml`, propriedade
  `plugin`). O Meu Hinário (`HymnDraftPreview`) só lê o `PresentationHub`: com primeiro hino, a
  primeira tela dele (`Presentation::startHymn`, a mesma regra do hub ao adicionar), buscado uma
  vez por rascunho (de novo só se a busca falhou e a biblioteca mudou) e redesenhado só se a
  configuração mudar; sem, a tela atual da apresentação
  escolhida (a principal) ou nada numa apresentação nova; nada muda na fila nem vai ao ar (o hino
  buscado na rede fica no cache). O que o quadro desenha (configuração, tela, letra oculta) sai de
  `HymnFrame::of`, a mesma regra do `PresentationHub::redraw`; quadro igual ao último não é
  regravado (o hub avisa a cada passo de qualquer apresentação). O quadro vai ao motor com fit
  "fill", como o input de plugin no ar (`LayerFit::Fill`), e por isso sai como o do input no ar:
  no tamanho do projeto e com o fundo transparente do rascunho (`plugincommon::FrameLook`, a mesma
  regra do `SlideOutput`, e `PresentationHub::frameFor`); um PNG 1920×1080 fixo deformaria a prévia
  num projeto de outra proporção. Mudou a resolução com o diálogo aberto, a prévia é refeita. A
  miniatura da prévia tem lado fixo de 640 px (`ThumbnailSizes::DraftSide`, em qualquer densidade):
  no tamanho do cartão (192 px numa tela comum) a letra do Hinário saía picotada e ampliada na
  caixa. Ao fechar, o `~AppController` solta o
  registro do controlador (`setPluginDrafts(nullptr)`, que encerra o pedido aberto com um
  `clearDraft`) antes de apagar os filhos. Teste em `tst_plugindrafts` e `tst_mh_draft`; contrato em
  [plugins/SISTEMA-DE-PLUGINS.md](plugins/SISTEMA-DE-PLUGINS.md).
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
  Câmera passa pelo `ObsDeviceGate` e só fica aberta enquanto o diálogo está aberto (trocar a
  câmera ou fechar o diálogo espera a antiga parar; ver "Fontes que seguram algo exclusivo"); camadas e
  gatilhos do rascunho são ignorados. `tst_obsdraftpreview` cobre imagem, título, vídeo, Lista
  com vídeo, isolamento (mostrada mas não ativa, fora dos canais, todo áudio mudo e sem
  monitoramento) e limpeza, com `tests/fixtures/azul-com-som.mp4`.
- Controles do vídeo (AddVideo; `DraftMediaControls.qml`): tocar/pausar, voltar ao início,
  "tempo / duração" e a faixa de posição na base do quadro. A regra fica em
  `DraftMediaTransport` (filho do `DraftPreviewController`, exposto como
  `App.draftPreview.media`; teste em `tst_draftmedia`): lê `Engine::mediaStatusChanged` com
  `DraftThumbnailKey` (a mesma chave do sinal da prévia) e manda `Engine::mediaCommand` /
  `seekMedia` com essa chave, que age só na mídia do rascunho, nunca num input do projeto. O
  `DraftPreviewController` diz a ela o que está no motor (`attach` ao mandar fonte nova,
  `detach` ao soltar, `setShown` com o vídeo na tela). Ficam ligados (`ready`) só com a prévia
  de vídeo na tela e a mídia já informada pelo motor; fonte nova ou `clear` esquecem a mídia
  anterior. "Voltar ao início" leva ao começo e deixa pausado, como o rewind do mockup (pausa se
  tocava, depois `seekMedia(0)`). O motor simulado não toca vídeo, então ali ficam desligados.
  Na libobs, `ObsEngineMedia.cpp` põe a mídia do rascunho (`ObsDraftPreview::mediaSource`) na
  leitura do `ObsMediaMonitor` e encaminha os comandos (`ObsEngine::mediaSourceOf`); o
  `InputModel` ignora a chave (não é input). O vídeo do rascunho segue sempre em loop (o
  "Repetir" do formulário vale para o input adicionado). Sem ponto de entrada no formulário
  ainda, "voltar" leva ao início do arquivo (o mockup diz "ponto de entrada").
- Controles do plugin sob a prévia: `InputType::draftControlsQml`, carregado por
  `PluginDraftControls.qml` (molde do `PluginInputForm`, com `form` e `controller`) logo abaixo
  do `DraftPreview`, só para input de plugin; mexem só no rascunho. O Hinário põe ali a posição
  e "Estrofe anterior / Próxima estrofe" (`state.firstVerse`; teste `tst_mh_draft`).
- A Bíblia (plugin `plugins/biblia`, [BIBLIA.md](plugins/BIBLIA.md)) desenha o quadro do
  rascunho pelo `BibleDraftPreview`: o versículo `state.firstPassage.verse` no visual do
  formulário (`state.style`); sem passagem escolhida, a tela atual da leitura do preset; versão
  ainda carregando, quadro vazio até chegar. Nunca muda a leitura, a fila nem os inputs.
- Ainda não: no Hinário e na Bíblia, a página `panel.html` na prévia (vai o quadro
  PNG do plugin, também com obs-browser) e a posição no cabeçalho do mockup AddHymnal (fica numa
  linha acima das setas); prévia dos plugins instalados pela ponte (mostram o aviso); a
  câmera em uso só foi validada no FakeEngine, falta conferir com aparelho real.

## Input Navegador e páginas de plugin (obs-browser)

Página da web ou overlay HTML como input (mockup AddBrowser), e a mesma fonte para a página de
um input de plugin (o `panel.html` do Meu Hinário). A fonte vem do obs-browser do OBS.app
(`browser_source`, Chromium Embedded Framework), sem compilar nada.

- Domínio (`src/core`): `InputKind::Browser` (nome `Browser` no preset, já existia no enum).
  `BrowserSource` lê e grava `Input::settings`: `url`, `width`/`height` (padrão 1920×1080,
  16–3840), `fps` (30, 60 ou 15), `zoom` (100, 125, 150, 200 %), `transparent` (padrão ligado),
  `css`, `pageAudio`, `reloadOnAir`, `stopOffAir`, `interact` (`pageAudio`, `reloadOnAir`,
  `stopOffAir` e `interact` começam desligados); valores fora dos limites (preset editado à mão)
  voltam ao padrão. `BrowserUrl` resolve o que o operador digita (`localhost:3000` vira http,
  um caminho absoluto vira file://) e diz por que não abre: vazio, um `[PORTA]`/`[ID-DA-LIVE]`
  dos atalhos prontos ainda por trocar (IPv6 entre colchetes não conta), esquema que não é
  http/https/file, sem servidor, arquivo que não existe. O `InputDraft` usa as duas (validação
  e o detalhe "Navegador · localhost:3000"); a prévia do "Adicionar input" abre quando há
  endereço (`DraftPreview`).
- Motor: `Engine::reloadBrowser(input)`, `setInputWebPage(input, BrowserSource)`,
  `supportsWebPages()` e a interação: `browserMouseMove/Leave/Click/Wheel`, `browserKey` e
  `browserFocus`, para um input (`DisplayTarget::Kind::Input`) ou para a prévia do rascunho
  (`Kind::Draft`), com tipos simples do domínio (`PageInput.h`: `PagePointer` com a posição em
  fração do quadro, `PageClick`, `PageKey`). `SimulatedEngine`: sem página (o rascunho vira a
  janela de navegador com o endereço, no fundo claro ou "sem fundo", em `SimulatedDraftFrame`; os plugins continuam nos
  quadros PNG). `FakeEngine` registra recargas e páginas.
- libobs: `ObsBrowserSource` monta os settings do obs-browser (`url` ou `is_local_file` +
  `local_file`, tamanho, `fps_custom`/`fps`, `css`, `restart_when_active` = recarregar ao entrar
  no ar, `shutdown` = pausar fora do ar, `webpage_control_level` 0) e recarrega pelo botão
  `refreshnocache` das propriedades (a mesma fonte: o input no ar não pisca para o preto). O CSS
  junta o padrão do obs-browser (sem margem nem rolagem), fundo transparente ou branco, o zoom
  (`html { zoom }`) e o CSS do operador. O som passa sempre pela libobs (`reroute_audio`; sem
  isso o CEF tocaria direto na saída do sistema) e a fonte fica muda com "Áudio da página"
  desligado; ligado, vai ao program como o som de um vídeo (ganho na aba Áudio, mudo do input no
  ♪ do cartão; a fonte fica muda se qualquer um dos dois pede), só ao Master, nunca aos buses.
  O CEF do OBS.app deixa o WebAudio tocar sem gesto do usuário (conferido no
  `tst_obsbrowseraudio`; a página do teste chama `resume()` enquanto o contexto não está
  "running", então uma página de plugin deve fazer o mesmo). Fora do ar a página continua tocando (o medidor da fonte mostra), mas
  nada chega ao Master. O medidor da libobs mede antes do mudo: o medidor por input
  (`ObsInputMeters`) mede o input mudo e a interface esmaece, como nos canais. O obs-browser
  não desenha (CEF `WasHidden`) enquanto a fonte não está "showing", e o preview, as miniaturas
  e os displays de input do 4clip não passam pelo canal de saída, que é o que marca isso na
  libobs. O `ObsShownInputs` marca (`obs_source_inc_showing` na cena do input) só o que o 4clip
  mostra de fato: o preview, as miniaturas pedidas pela grade (`setThumbnailKeys`) e os
  displays de um input; o program e os overlays a libobs marca sozinha, a prévia do rascunho o
  `ObsDraftPreview`. Assim uma página que ninguém vê não ocupa um Renderer do Chromium. Com
  "Pausar quando fora do ar" (mockup: "enquanto o input não está em preview nem program") a
  página conta só no preview e no program: fora deles o obs-browser a fecha (`shutdown`) e o
  cartão fica sem imagem; ao ir para o preview ela abre de novo, antes do corte. Custo: ver
  "Custo das páginas" abaixo. `ObsSourceFactory::browserLayers`: página transparente sem fundo
  (overlay), opaca com preto em volta de outra proporção (`LayerFit::Whole`, inteira sem
  margem); endereço que não abre ou obs-browser fora do pacote viram placeholder.
- Custo das páginas (medido em 20/11/2026, Apple M5 com 10 núcleos, build Debug com libobs, Qt
  offscreen, página 1920×1080 a 30 fps com uma contagem regressiva em `requestAnimationFrame`,
  médias de 15 amostras de `ps` depois de 12 s; %CPU de `ps`, 100% = um núcleo). "4clip" é o
  4clip.app com o preset aberto e as páginas nos cartões da grade; os outros modos são do
  `bench_obsbrowserload` (`tests/`, fora do ctest: `cmake --build <build> --target
  bench_obsbrowserload`), o mesmo `ObsEngine` sem a interface. Auxiliares = os `Helper` do CEF
  (GPU, rede, armazenamento e um Renderer por página aberta).

  | Páginas | Situação | Principal | Auxiliares | Total |
  |---|---|---|---|---|
  | 0 | 4clip, sem páginas | 8,5% · 241 MB | — | 8,5% · 241 MB |
  | 1 | 4clip, na grade | 14,0% · 363 MB | 19,0% · 486 MB (5) | 33,0% · 849 MB |
  | 4 | 4clip, na grade | 17,0% · 421 MB | 52,9% · 936 MB (8) | 69,9% · 1357 MB |
  | 8 | 4clip, na grade | 23,0% · 500 MB | 79,3% · 1569 MB (12) | 102,3% · 2069 MB |
  | 0 | motor, sem páginas | 2,2% · 139 MB | — | 2,2% · 139 MB |
  | 1 | motor, na grade | 7,8% · 249 MB | 18,2% · 489 MB (5) | 26,0% · 738 MB |
  | 4 | motor, na grade | 12,3% · 305 MB | 47,3% · 935 MB (8) | 59,5% · 1240 MB |
  | 8 | motor, na grade | 20,0% · 379 MB | 85,3% · 1576 MB (12) | 105,4% · 1954 MB |
  | 1 | motor, fora da grade | 2,5% · 227 MB | 0,2% · 466 MB (5) | 2,7% · 694 MB |
  | 4 | motor, fora da grade | 2,8% · 232 MB | 0,4% · 849 MB (8) | 3,2% · 1081 MB |
  | 8 | motor, fora da grade | 2,8% · 239 MB | 0,9% · 1360 MB (12) | 3,7% · 1599 MB |
  | 1 | motor, "Pausar quando fora do ar" | 3,9% · 214 MB | 0,2% · 238 MB (3) | 4,1% · 452 MB |
  | 4 | motor, "Pausar quando fora do ar" | 5,6% · 218 MB | 0,2% · 238 MB (3) | 5,8% · 456 MB |
  | 8 | motor, "Pausar quando fora do ar" | 8,3% · 225 MB | 0,2% · 238 MB (3) | 8,5% · 462 MB |
  | 1 | motor, no program | 6,7% · 247 MB | 18,0% · 488 MB (5) | 24,7% · 735 MB |

  Leitura: a primeira página paga uma vez o CEF (o principal carrega o Chromium e abrem os
  auxiliares fixos de GPU, rede e armazenamento): ~25% de um núcleo e ~600 MB a mais que o 4clip
  sem páginas. Cada página animada à vista a mais (grade, preview, program, display) custa ~10%
  de um núcleo (quase tudo no Renderer dela) e ~170 MB. Fora da grade (outra aba, nenhum
  cartão nem monitor) ela não desenha (CEF `WasHidden`) e quase não gasta CPU, mas o Renderer
  continua aberto (~130 MB cada). Com "Pausar quando fora do ar" o obs-browser fecha o Renderer e sobram
  só os três auxiliares fixos (~240 MB, uma vez); o que cresce no principal é a miniatura vazia
  de cada cartão. Recomendação: até ~4 páginas animadas à vista é tranquilo num computador
  recente; acima disso, ou num computador mais fraco, deixar as páginas que não vão ao ar
  agora numa aba própria da grade ou com "Pausar quando fora do ar" (a página recomeça ao voltar ao
  preview: não serve para quem precisa manter o estado, como um placar), e preferir 30 fps (60
  dobra o Renderer). Diminuir o fps só enquanto a página aparece apenas na grade não foi feito:
  o obs-browser recria o navegador (recarrega a página) quando o fps muda, e a página que
  ninguém vê já não desenha.
- Interação (libobs): `ObsPageInput` acha a página na cena do input (o item do conteúdo, embaixo
  na cena externa, e dentro dele o `browser_source`) e leva o ponto do quadro até o pixel da
  página pelo inverso das transformações de desenho dos dois itens (`obs_sceneitem_get_draw_transform`
  + recorte): aba Posição, página de outra proporção inteira no quadro e recorte entram sem conta
  própria. O zoom é CSS (`html { zoom }`), resolvido pelo Chromium: o clique vai em pixels da
  página. Chega por `obs_source_send_mouse_move/click/wheel`, `obs_source_send_key_click` e
  `obs_source_send_focus`; os modificadores viram `INTERACT_*` (no macOS o Ctrl do Qt é o
  Command). Tecla: `native_vkey` = código da página (`PageInput::domKeyCode`, o VK do Windows
  que o Chromium usa em `event.keyCode`), `native_scancode` = keyCode do macOS, texto em UTF-8.
  Fora da página (faixas), apertar e rolar são ignorados, soltar vale e o movimento vira "o mouse
  saiu". Ligar ou desligar "Permitir interação" não recria a página (`BrowserSource::engineSettings`
  no `InputsController::affectsSource` e no `DraftPreview::sameSource`).
- Ferramentas (F12): desligado. O obs-browser do OBS.app não oferece DevTools numa fonte de
  navegador (OSR); ele passa ao CEF os argumentos de `obs_set_cmdline_args`, então a depuração
  remota (`--remote-debugging-port`) seria possível, mas só ao iniciar o CEF e aberta até fechar
  o 4clip, para qualquer programa do computador, com controle total das páginas (inclusive
  `file://`). Não dá para abrir só enquanto o operador pede; por isso não foi ligada.
- Página de plugin: `ObsInputScenes::setWebPage` guarda a página por input (como os quadros,
  em `PluginOutputs`, com o plugin dono) e a põe por cima da imagem do plugin, que fica vazia
  (um lower third transparente não mostra o quadro antigo); página vazia tira a fonte e volta ao
  quadro. Refazer a cena reaplica, se o input continua do mesmo plugin: noutro preset o mesmo id
  com outro plugin (ou outro tipo) esquece a página e o quadro.
- Controlador: `BrowserController` (App.browser): `reload(input)` só para inputs Navegador
  (botão das propriedades e `BrowserReload` da API). `DraftPreviewController::reload` refaz a
  fonte da prévia ("Recarregar página" do diálogo). `BrowserInteractionController`
  (App.browserInteraction) decide quando a página aceita mouse e teclado: input Navegador com
  "Permitir interação", num motor com páginas; na prévia, só com ela na tela (`shownDraft`) e a
  opção ligada no rascunho (`draftInteractive`, selo "CLIQUE PARA INTERAGIR"); modo Interagir
  de um input por vez (`begin`/`end`, `input`), que termina sozinho quando o input some, a
  opção desliga ou outro preset abre (os ids se repetem entre presets); ao terminar, e quando a
  prévia deixa de aceitar, a página perde o mouse e o foco. Ignora superfície que não aceita
  agora e botões laterais do mouse; fora do quadro, ignora apertar e rolar, o movimento vira "o
  mouse saiu" e soltar (ou arrastar com o botão apertado) vale na borda do quadro, para o botão
  não ficar preso na página.
- Telas: `BrowserForm` (atalhos prontos `BrowserShortcuts`, só ao adicionar; `BrowserUrlField`,
  que ao adicionar vai ao rascunho a cada letra, para o aviso e o botão acompanharem o que está
  escrito, com a prévia esperando a pausa, e nas propriedades vale ao terminar de digitar, para
  cada pausa não recarregar a página no ar; `BrowserSizeFields`, com o tamanho fora da lista como
  "personalizado"; comportamento; CSS, que vale ao sair do campo, e "Adicionar input" e
  "Recarregar página" tiram o foco do campo antes; "Recarregar página" nas propriedades) e `BrowserPreviewInfo` sob a prévia (recarregar e o resumo); selo
  SEM FUNDO no cabeçalho da prévia. "Permitir interação" é um interruptor do comportamento;
  ligado, a prévia do diálogo recebe mouse e teclado (`PageInputArea`, item C++ por cima da
  miniatura, com a posição em fração do quadro) e as propriedades ganham "Interagir", que abre
  `BrowserInteractWindow` (Loader em `PropertiesPanel.qml`, ligado a
  `App.browserInteraction.input`; fechar o painel não fecha a janela): janela própria (o mockup
  não tem tela para isso) com a página grande no vídeo nativo (a `VideoSurface` deixa os cliques passarem para o QML), aviso quando o
  input está no program, "Sair" e Esc. Com o foco na `PageInputArea`, todas as teclas são da
  página: o `ShortcutKeyFilter` não dispara atalhos do switcher (Espaço, B, números) e nenhum
  atalho fixo pega a tecla antes. Esc nunca vai para a página: na janela sai do modo; na prévia
  devolve o foco ao diálogo (um segundo Esc o fecha). "Ferramentas (F12)" fica desligado (ver
  acima).
- API: inputs `browser` levam `url` no `state`; função `BrowserReload&input=…` (permissão Inputs).
- Pacote: `fourclip_bundle_obs_browser` (cmake/Libobs.cmake, script `cmake/bundle-obs-browser.sh`)
  copia o `obs-browser.plugin`, o `Chromium Embedded Framework.framework` só com as traduções do
  Chromium em pt-BR, en e es (~260 MB em vez de ~310; reassinado ad-hoc quando muda, porque mexer
  nos recursos quebra o selo do OBS), o `obs-frontend-api.dylib` (as chamadas de frontend viram
  nada sem o OBS) e os quatro auxiliares do CEF com o nome do executável (`4clip Helper.app`,
  `4clip Helper (GPU|Renderer|Plugin).app`: é onde o CEF os procura), com Info.plist ajustado e
  assinatura ad-hoc com os entitlements originais (JIT do V8). O 4clip.app fica com ~405 MB.
  O CEF só é recopiado e reassinado quando o do OBS.app muda (carimbos em
  `<build>/obs-browser-stamps`, fora do .app). O `obs-browser` não está em `FOURCLIP_OBS_PLUGINS`
  (os pacotes de teste sem CEF não o levam); o `ObsRuntime` o carrega por
  `FOURCLIP_OBS_BROWSER_PLUGIN`. `FOURCLIP_WITH_BROWSER=OFF` deixa tudo isso de fora (e tira do .app o
  que um build anterior deixou): o input Navegador vira placeholder e os plugins voltam aos
  quadros. Um Qt só no processo: o obs-browser liga com `@rpath/QtCore` 6.x
  (feito no 6.11.1) e usa o Qt 6.12 do 4clip (conferido com `DYLD_PRINT_LIBRARIES`).
- Runtime: o `ObsRuntime` passa só o caminho do executável como argumentos do CEF
  (`obs_set_cmdline_args`), prepara o NSApp com os protocolos do Chromium (`CefAppSupport`) e
  pula plugin ausente do pacote. No macOS o CEF roda na thread principal, bombeado pelo laço de
  eventos do Qt, e só inicia na primeira fonte de navegador. Fechar o 4clip com páginas abertas:
  o `ObsEngine` solta as cenas e o `obs_shutdown` encerra o CEF. Se o CEF falha ao iniciar
  (perfil em uso por outro 4clip, "CEF failed to initialize"), ele tira do Apple Event Manager o
  tratador dos links (`kAEGetURL`) que o Qt instalou pelo `NSAppleEventManager`, e o
  `~QGuiApplication` derrubava o app ao removê-lo (macOS 26). O `UrlEventHandlerGuard`
  (src/platform), declarado no `main.cpp` logo depois do `QGuiApplication`, devolve antes disso o
  tratador do `NSAppleEventManager` (`tst_urleventhandlerguard`).
- Testes: `tst_browserinput` (domínio, endereço, rascunho, preset, controlador, prévia, API),
  `tst_pluginwebpages` (regras do host para a página de plugin), `tst_obsbrowseraudio` (libobs e
  CEF: um tom do WebAudio de uma página local chega ao medidor da fonte e à mixagem do Master,
  numa porta de teste que nunca toca, e não ao bus A; o ganho da aba Áudio vale; o mudo do input
  e "Áudio da página" desligado calam, também com a fonte refeita e na página web de plugin, e
  tirar o mudo do input não liga a página; fora do ar o Master não ouve), `tst_obsaudio` (o
  mudo do input num vídeo no ar, também refeito) e `tst_obsbrowser` (libobs e
  CEF de verdade pelo `ObsEngine`: pixels de uma página local na miniatura do input, overlay
  transparente, recarregar relê o arquivo, página de plugin de um servidor em 127.0.0.1 no lugar
  do quadro, o `panel.html` do Meu Hinário pelo `PanelServer` e fechar com páginas abertas em
  menos de 10 s, e a interação: clique numa página quadrada com faixas, que só acerta o alvo com
  a posição levada até a página, tecla que escreve no campo focado e roda). `tst_browserinteraction`
  (regras do controlador, posição na prévia, códigos de tecla, `PageInputArea`, a opção não
  recriar a página). Fora: ferramentas do Chromium, mudar a página no ar sem recarregar (trocar
  uma opção, menos a interação, refaz a fonte), cursor da página (o CEF não devolve o cursor
  pela libobs), assinatura e notarização com o CEF, Windows; ligar ou desligar "Áudio da página"
  ainda refaz a fonte (a página recomeça; bastaria o mudo); o fader e o mudo do Master e o
  medidor dele ainda não incluem o som dos inputs (vídeo, página), só os canais do mixer.

## Como o modelo do vMix vira libobs (etapa 2)

| 4clip / vMix            | libobs                                                        |
|------------------------|---------------------------------------------------------------|
| Input                  | duas `obs_scene` privadas: a externa (vai ao ar) tem o item do conteúdo e as camadas; a de conteúdo tem as fontes do próprio input |
| Aba Imagem             | filtros `chroma_key_filter_v2` / `luma_key_filter_v2` / `color_filter_v2`, nessa ordem, na cena de conteúdo (`ObsImageFilters`) |
| Aba Posição            | transformação e recorte do item do conteúdo (`ObsPlacement`); enquadramento no item da fonte de vídeo (`ObsFrameFit`) |
| Aba Áudio              | volume, sync offset e filtros de áudio nas fontes do input (`ObsAudioFilters`) |
| Aba Camadas            | cenas de outros inputs como itens da cena externa (`ObsLayerStack`) |
| Preview / Program      | duas cenas ativas; o program vai para o canal de saída 0      |
| Transição (Fade, Wipe…) | `obs_source` de transição (`fade_transition`, `wipe_transition`…) |
| T-bar                  | `obs_transition_set_manual_time`                              |
| Overlay 1–3            | canais de saída 1–3 (`obs_set_output_source`) por cima do program |
| FTB                    | transição para uma cena preta                                 |
| Gravar / Transmitir    | `obs_output` (ffmpeg_muxer / rtmp_output) + encoders; um rtmp_output com encoders próprios por destino |
| MultiCorder (ISO)      | por input: `obs_view` com a cena do input + `obs_view_add2` (vídeo próprio) + encoder de vídeo + `ffmpeg_muxer`; o AAC do program para todos; input só de áudio: capture callback da fonte de mídia → `AudioRing` → WAV (`ObsAudioIsoSet`) |
| Teste de desempenho    | por formato, `obs_canvas_create_private` (mix próprio no formato) com cenas de teste e `fade_transition`, encoder da gravação + `ffmpeg_muxer` para .mov temporário; tempo de GPU por consultas `GL_TIME_ELAPSED` entre marcadores nos canais do canvas (`ObsGpuProfiler`), `obs_get_average_frame_time_ns`, quadros atrasados/pulados, `os_cpu_usage_info` |
| Replay                 | `replay_buffer` (obs-ffmpeg) com os encoders do program (`ObsProgramEncoders`); `save` e `get_last_replay` pelo proc_handler |
| Chave de transmissão   | cofre do sistema (`SecretStore`, ver "Cofre de segredos"), pelo id do destino |
| Tela cheia (telão)     | janela Qt no monitor escolhido renderizando o canal de saída  |
| Multiview              | janela Qt com um `obs_display` por quadro (program, preview, inputs) |
| Saída NDI              | program: mix principal em UYVY; preview/input: `obs_view` próprio + `obs_view_add2` em BGRA; quadros crus por uma saída privada só de vídeo (`ObsRawVideoOutput`, `fourclip_raw_video`) + `audio_output_connect` no Master → `NdiSendWorker` → libndi carregada em execução |
| SDI / câm. virtual     | etapa 4: `obs_output` do plugin DeckLink e `virtualcam_output`, um por saída externa |
| Input Stream (SRT, RTMP, HLS) | `ffmpeg_source` de rede (`ObsStreamSource`) com o filtro `fourclip_signal_probe` contando quadros (sinal) |
| Input NDI              | fonte própria `fourclip_ndi_source` (vídeo assíncrono + som, `ObsNdiSource`/`ObsNdiCapture` com `NdiReceiver`) com o `fourclip_signal_probe`; busca por `NdiDiscovery` |
| Input Navegador, página de plugin | `browser_source` do obs-browser (`ObsBrowserSource`), "showing" só quando o 4clip mostra o input (`ObsShownInputs`); a do plugin por cima da imagem dele |
| Preview no app         | `obs_display` desenhando dentro de um item QML (janela nativa) |
| Conta-gotas (quadro cru) | cena privada temporária com os itens da cena conteúdo (mesmas fontes, sem os filtros dela), `gs_texrender` + `gs_stagesurface` lidos na hora (`ObsInputFrame`) |
| Prévia do "Adicionar input" | cena própria fora das cenas dos inputs (`ObsDraftPreview`, um `ObsInputScenes` só dela, mesma `ObsSourceFactory`), nunca num canal de saída; fontes mudas e sem monitoramento |
| Câmeras do sistema | `ObsCameraScan`: `PlatformDevices::scanCameras` num `QtConcurrent::run` (COM próprio no Windows), uma enumeração para lista e resoluções; resoluções guardadas para a fábrica e `cameraResolutions` |
| "Repetir" do Vídeo no ar | `ObsInputScenes::setMediaLooping`: `obs_source_update` só com `looping` no `ffmpeg_source`, que não reabre o arquivo (o vídeo segue de onde está; `tst_obsmedia`) |

## Roteiro

1. **Interface** (feito): janela principal, motor simulado, saída em tela cheia.
2. **Motor libobs** (feito, falta conferir com dispositivos): `ObsEngine`, cenas por input, transições reais (Fade, Merge, Wipe com direção, Stinger com ponto de corte e trilha; ver "Transições"), overlays nos canais 1–3, FTB com fade, preview e program em janelas nativas, miniaturas reais na grade (render fora da tela), gravação em MP4 fragmentado, câmera padrão do sistema, microfone padrão no mixer com medidor, volume, mudo e Master. Falta conferir na tela: imagem da câmera, áudio do microfone e um arquivo gravado.
3. **Adicionar input e propriedades** (em andamento): feito: diálogo "Adicionar input" (casca A), formulários de Câmera, Captura de tela, Imagem, Vídeo/áudio, Lista/Playlist, Slides (PDF ou apresentação; ver "Slides do PowerPoint e do Keynote"), Título (texto), Navegador (página da web ou overlay HTML pelo obs-browser; ver "Input Navegador e páginas de plugin") Stream (SRT caller/listener, RTMP, HLS, RTSP, RIST, UDP; ver "Input Stream" acima) e NDI (fontes da rede, banda, áudio e tally; ver "Input NDI no Adicionar input"), prévia ao vivo no diálogo (seção "Prévia ao vivo do Adicionar input" acima), painel de propriedades ao vivo (nome, abas, configurações, duplicar, remover). Lista e Slides usam uma sequência de mídia (SequenceCursor + ObsSequencePlayer; páginas do PDF por SlideDeck com cache), com posição e setas ‹ › no cartão. Controles do vídeo na prévia do diálogo (tocar/pausar, voltar ao início, tempo; ver a seção da prévia) e "Repetir" do Vídeo ligado e desligado no ar pela barra de mídia e pelas propriedades, na mesma fonte (`Engine::setMediaLooping`, regra em `core/VideoLoop`: o painel aberto antes do ↻ não desfaz a repetição ao salvar; na Lista a repetição continua só pelas propriedades, refazendo a fonte). Prévia dos plugins no diálogo pelo próprio plugin (o Hinário desenha o quadro; ver a seção da prévia). Falta: no Hinário, a página `panel.html` na prévia do mockup AddHymnal, trecho (entrada/saída) do vídeo do mockup AddVideo, no NDI os IPs extras da procura e a coluna de formato; no Navegador, as ferramentas do Chromium (a depuração remota do CEF não dá para abrir só sob pedido; ver "Input Navegador"), com a interação feita (prévia e modo Interagir); no Stream, do mockup AddNetwork: "Testar conexão", "Escutar em" para `udp://@`/`rist://@` (o SRT listener já escuta numa interface só). Painel de propriedades com as abas Imagem (cor, chroma key, luma key para fundo preto), Posição (enquadramento Ajustar/Preencher/Esticar/Tamanho original de Câmera, Tela, Vídeo e Stream, zoom, pan, rotação, recorte, posições prontas; resolução da câmera no formulário dela), Áudio (ganho, atraso, noise gate, equalizador de 3 bandas, compressor e solo nos fones; envio por input aos buses na etapa 4), Camadas (até 10 inputs por cima, sem ciclos) e Gatilhos (overlay, gravação e webhook ao entrar/sair do ar).
4. **Configurações e transmissão** (em andamento): feito: presets `.4clip` (JSON versionado por `ProjectSerializer`, tipos de input pelo nome; transmissão sem as chaves, atalhos do preset e saídas/multiview como partes opcionais, ver "Presets: o que o preset guarda"), tela de presets (novo, modelos por tipo de evento, abrir arquivo, recentes, abrir ao iniciar, arquivos faltando com "Localizar…"), "Salvar preset" e Cmd+S com "Empacotar mídias junto", salvamento automático a cada 5 min (ver "Presets: mídias" acima). Configurações (casca B) com Geral (idioma, pasta de mídia, abrir ao iniciar, confirmar ao fechar, impedir repouso) e Transmissão: até 3 destinos RTMP/RTMPS ao mesmo tempo (YouTube, Facebook, personalizado), cada um com qualidade, encoder e áudio próprios (`ObsStreamer`, uma saída e encoders por destino), reconexão automática e gravar junto. As chaves ficam no cofre do sistema (`SecretStore`), nunca no preset. Gravação: qualidade (H.264 alta/econômica, HEVC, ProRes 422 Proxy), MP4/MOV, pasta, nome com {preset}/{data}/{hora}, divisão por tamanho ou tempo (partes nomeadas pela libobs), espaço em disco e gravações recentes (`RecordingController` monta o `RecordingTarget`; `ObsRecorder` escolhe o encoder pelo codec, de preferência VideoToolbox). MultiCorder (ISO) e replay (ver "MultiCorder e replay" abaixo). Saída NDI na libobs (ver "Saída NDI no ObsEngine"). Falta: login na conta do YouTube (evento agendado), SDI/câmera virtual na libobs (a tela de Saídas externas e multiview já existe); na saída NDI, escolher o bus (A–E) por saída, "program sem fundo", número de receptores na coluna SITUAÇÃO e o custo dela no "Impacto no computador", verificar atualizações. Tema claro e "Do sistema": feitos (ver Configurações › Geral acima). Vídeo: espaço e faixa de cor do program e escala da transmissão em outra resolução com o filtro do preset (ver "Configurações de áudio e vídeo"); baixa latência sempre ligada (câmeras sem buffer); escolher a GPU fica desligado (Mac com uma só).
5. **API** (em andamento): feito o núcleo em `src/api` (ver "API" abaixo e [API.md](API.md)): WebSocket (porta 4600) com hello e token, funções no estilo do vMix, state e eventos; HTTP (4601) com `/api/v1/function` e `/api/v1/state`; token principal no cofre do sistema; clientes conectados com desconectar; tela Configurações › API e WebSocket (`ApiSettingsPage.qml`; os itens que faltam aparecem desligados). Webhooks (ver "Webhooks" abaixo e [WEBHOOKS.md](WEBHOOKS.md)): feito o núcleo em `src/webhooks` (catálogo de eventos, envelope assinado com HMAC-SHA256, fila com tentativas 10/30/90 s, pausa automática após 3 falhas, histórico de 50 entregas por 7 dias, teste e reenvio, ação de gatilho "Enviar webhook"); telas Configurações › Webhooks e Novo/Editar webhook. Eventos de plugins (`hymn.changed` do Meu Hinário) chegam aos webhooks e à API pelo `PluginEventBridge`; `bible.changed` vem do plugin Bíblia. Permissões por token (tokens extras por aparelho, Leitura/Inputs/Transmissão/Áudio, revogar) e pareamento do app mobile por código de 6 dígitos (ver "API" abaixo). Funções de áudio (volume, mudo, envio aos buses, Master, buses A–E) e o `audio` no state. Servidor obs-websocket v5 (porta 4455, `src/api/obsws`, ver "API" abaixo) com o cartão em Configurações › API e WebSocket. Para o app 4clip Remoto (`mobile/`): QR do pareamento (gerador próprio em `src/core/QrCode`), anúncio mDNS `_fourclip._tcp` (Bonjour no macOS; Windows 10+ por `DnsServiceRegister` e Linux por Avahi escritos, **ainda não compilados nem testados**), nome do preset e do computador no hello/state (evento `project`), snapshot JPEG pelo HTTP (das miniaturas) e funções do hinário (`HymnNext`, `HymnStanza`…, busca `HymnSearch` no cache local, fila com `HymnQueueAdd`/`HymnQueueRemove`/`HymnQueueMove` e `PluginAction`, com o `hymnal` no state). Falta: compilar e conferir o anúncio mDNS e o cofre de segredos (Gerenciador de Credenciais, libsecret) no Windows e no Linux (inclusive o nome com ponto no Windows e o link com a libavahi-common).
6. **Plugins** (em andamento): feito o núcleo (contrato, registro, Configurações › Plugins, ações em atalhos e gatilhos, quadro de plugin no motor), a fonte web local (`WebPage` do `PluginHost`, pelo mesmo `browser_source` do input Navegador; ver "Input Navegador e páginas de plugin"), os plugins externos em processo separado com pacote `.4clipplugin` e loja (ver "Plugins") e o plugin do Meu Hinário (conta por código, cache offline, busca, apresentação compartilhada entre inputs, cartão, aba, janela Hinário, letra desenhada pelo `panel.html` do Meu Hinário quando o motor tem o obs-browser) e o plugin Bíblia (versões baixadas do Meu Hinário sem conta e conferidas por sha256, usadas sem internet; busca por referência e por palavra, leitura e fila do evento compartilhadas pelos inputs Bíblia, visual por input, aba, janela Bíblia, Configurações › Plugins › Bíblia, `bible.changed` e `state.bible`; ver [BIBLIA.md](plugins/BIBLIA.md)). Também o plugin Placar, para gincanas e campeonatos da igreja (times, pontos, períodos e relógio por esporte, um jogo por preset mostrado por todos os inputs Placar, barra no topo ou tela cheia, relógio correndo dentro da página, cartão com +1 e relógio, aba, janela Placar, Desfazer, recuperação do jogo depois de queda, ações `placar.*` pela API, `scoreboard.changed` e `state.scoreboard`; ver [PLACAR.md](plugins/PLACAR.md)). Os plugins externos levam pela ponte também a página web (só na porta que o 4clip reservou para o processo), o QML do pacote (`qml/`, importações conferidas) e o controlador como réplica dinâmica; `NextItem`/`PreviousItem` da API seguem as setas (ação próxima/anterior do plugin). Falta: a prévia do rascunho no "Adicionar input" para os plugins externos, módulo `FourclipUi.Plugin` sem `App` para o QML do pacote, modelos de lista no controlador, consultas/parâmetros/`publishState` pela ponte; tela de Bíblia e de placar no app do celular. Hinário, Bíblia e Placar não são tipos de input do 4clip; vêm por plugin.

## API

Para quem integra: [API.md](API.md). Por dentro (`src/api/`):

- `ApiFunctions`: funções por nome (Cut, QuickPlay, PreviewInput, OverlayInput1In...), sem rede,
  pelos mesmos controladores dos botões e atalhos. Input por número na grade, nome ou `id:<InputId>`
  (`ApiInputs`). Função nova = uma linha na tabela de `ApiFunctions`, com a permissão que exige;
  `execute()` recebe as permissões do token e responde `forbidden` sem rodar nada.
- `ApiState`: `state()` e os eventos (project, program, preview, overlays, ftb, recording,
  streaming, multiCorder, replay, inputs, audio, transitions), emitidos só quando o conteúdo
  muda. `identity()` ({project, host, httpPort, wsPort}) vai no `hello` e no `state`: o nome do
  preset chega do `AppController` (`setProject`, ligado a `projectChanged`) e o endereço do
  `ApiController` (`setEndpoint`). Estados de plugins (`PluginRegistry::apiStates`, hoje o
  `hymnal`) entram no `state` com a chave do plugin e saem como evento de mesmo nome quando mudam;
  chaves do 4clip (`isReservedKey`) são recusadas já no `PluginContext`. Evento
  novo = uma linha na tabela de `ApiState`. Grupos de funções e de dados com controlador próprio
  ficam em arquivos à parte (`ApiAudioFunctions`/`ApiAudioState`,
  `ApiTransitionFunctions`/`ApiTransitionState`), ligados só quando o `ApiTargets` traz o
  controlador.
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
- `HttpApiServer`: QHttpServer em `/api/v1/function` e `/api/v1/state` (GET/POST) e
  `/api/v1/snapshot` (GET), token por `Authorization: Bearer` ou `token=`; 401 sem token, 403
  sem a permissão, 400 se a função falha. Sem CORS. Sem pareamento.
- `ApiSnapshots`: os JPEGs do `/snapshot`. Não renderiza: pede ao `ThumbnailHost`
  (`setRequestedKeys`, somadas às chaves das `ThumbnailView` da tela) só os alvos pedidos nos
  últimos 5 s, guarda o quadro mais recente de cada um (`frameReady`) e faz o JPEG uma vez por
  quadro e degrau de largura (160/320/480/640); alvo esquecido perde o quadro (nunca serve
  imagem velha). Program e preview ficam pedidos; um input só é pedido ao motor quando o quadro
  guardado passa de 1 s e sai quando chega um novo (o motor desenha cada miniatura a 10 por
  segundo, então pedir sem parar custaria isso por input). Relógio injetável.
- `ApiPluginFunctions`: `PluginAction` (ação de plugin ativo marcada `plugin::Action::remote`,
  só com os parâmetros que ela declara) e a tabela
  das funções do hinário (`HymnNext` → `meuhinario.next`, `HymnStanza` → `meuhinario.stanza`…;
  função nova = uma linha). Permissão Inputs; plugin desativado → `not_available`
  (`ApiResult::notAvailable`). As ações com parâmetros chegam ao plugin por
  `FourclipPlugin::runActionWith`. As `Hymn*` sem `input` usam o `input` do `state.hymnal`
  (a apresentação que o app mostra). `HymnQueueRemove`/`HymnQueueMove` conferem as posições
  contra o `state.hymnal.queue` antes (`ApiQueuePositions`, para o erro dizer o motivo).
  `HymnSearch` é uma consulta (`addQueriesTo`, permissão Leitura): pede ao plugin por
  `PluginRegistry::query` → `FourclipPlugin::query` e devolve os campos dele na resposta
  (`ApiResult::fields`, ao lado de `ok`: no "result" do WebSocket e no JSON do HTTP).
- `ApiPairingLink` + `ApiEndpoint`: o link do QR (`fourclip://pair?host&port&code&name&http`), sem o
  nome se não couber num QR versão 10 e vazio com host de loopback (sem rede). `ApiPairing::link` só existe com código válido e o
  WebSocket aberto; o `ApiController::updateEndpoint` avisa pareamento, state e anúncio quando IP,
  portas abertas ou servidores mudam. O QR é desenhado pelo `QrCodeView` (src/display, preto sobre
  branco, zona de silêncio de 4 módulos) a partir do `QrCode` (src/core: modo byte, correção M,
  versões 1–10, máscara pela penalidade da norma; `QrCodewords` faz cabeçalho, Reed-Solomon e
  intercalação, `QrPenalty` as 4 regras). Teste de ida e volta pelo `CIDetector` do macOS
  (`tst_qrdecode`, Objective-C++).
- `ApiAnnouncement`: o anúncio mDNS `_fourclip._tcp` na porta do WebSocket enquanto ele está aberto,
  TXT `name`, `protocol`, `version`, `http` (só com o HTTP); muda → anuncia de novo; desliga ou
  fecha → retira. Nome da instância cortado em 63 bytes UTF-8; recusa na hora ou anúncio que cai
  depois (`ServiceAnnouncer::setLostHandler`) → nova tentativa a cada 5 s. Pela porta `ServiceAnnouncer` (src/platform): `MacServiceAnnouncer` (dns_sd.h,
  `DNSServiceRegister`, resposta lida no laço do Qt por um `QSocketNotifier` no
  `DNSServiceRefSockFD`); `WindowsServiceAnnouncer` (windns.h, `DnsServiceRegister`/
  `DnsServiceDeRegister` da dnsapi, Windows 10+; a resposta vem numa thread do sistema e passa à
  principal pelo laço do Qt; o pedido vive até a última resposta dele, com a etapa disputada por
  `std::atomic` entre a resposta e a retirada); `AvahiServiceAnnouncer` (avahi-client com
  `AvahiThreadedPoll`; a thread principal mexe com a trava do laço; colisão de nome →
  `avahi_alternative_service_name`; cliente com `AVAHI_CLIENT_NO_FAIL` espera o daemon subir, e
  um cliente que caiu é refeito no próximo anúncio). No Windows o nome da instância vai inteiro
  (`instância._fourclip._tcp.local`), com `.` e `\` escapados (`N\. Sra\.`). No Linux o CMake procura
  `avahi-client` e `avahi-common` pelo pkg-config (opção `FOURCLIP_WITH_AVAHI`, ligada); sem eles,
  `NullServiceAnnouncer`. **Os dois de
  Windows e Linux foram escritos no macOS e não foram compilados nem testados** (só a sintaxe
  conferida contra cabeçalhos de mentira); o build do macOS não muda. O nome do computador vem
  de `computerName()` (src/platform/ComputerName: nome amigável do macOS por
  `SCDynamicStoreCopyComputerName`, senão `QSysInfo::machineHostName`), o mesmo no anúncio, QR,
  hello e state. A composição fica em `src/app/AppControllerApi.cpp`.
- Cofre de segredos (`SecretStore`, src/platform): tokens da API, chaves de transmissão, segredos
  de webhook e da nuvem, por chave (`api/token`, `webhooks/<id>/secret`…). `makeSystemSecretStore`
  escolhe pelo sistema: `KeychainSecretStore` (macOS, senha genérica do serviço "4clip", só neste
  aparelho e com a sessão desbloqueada); `WindowsSecretStore` (Gerenciador de Credenciais,
  credencial genérica `4clip/<chave>` com `CRED_PERSIST_LOCAL_MACHINE`, limite de
  `CRED_MAX_CREDENTIAL_BLOB_SIZE` bytes, link com advapi32); `LibsecretSecretStore` (Secret
  Service pela libsecret-1, esquema `io.fourclip.studio.Secret` com atributos `service` e `account`,
  coleção padrão). Os três separam "não existe" (`Missing`: `errSecItemNotFound`,
  `ERROR_NOT_FOUND`, nulo sem `GError`) de "não deu para ler" (`Failed`: qualquer outro erro, como
  cofre trancado ou Linux sem Secret Service rodando). No Linux o CMake procura `libsecret-1` pelo
  pkg-config (opção `FOURCLIP_WITH_LIBSECRET`, ligada); sem ela, `MemorySecretStore` com aviso no log
  ao abrir, e os segredos somem ao fechar. `FOURCLIP_MEMORY_SECRETS=1` força a memória em qualquer
  sistema (capturas, testes manuais). Nome, rótulo e bytes (UTF-8, limite) ficam em
  `SecretEncoding`, com teste (`tst_secretencoding`). **Os cofres do Windows e do Linux foram
  escritos no macOS e não foram compilados nem testados.**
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
  servidores, token mascarado, `ApiClientModel` (os clientes dos dois servidores WebSocket, com o
  `protocol` de cada um; ids únicos entre eles por um `ApiClientIds` compartilhado, e
  `disconnectClient` vai ao servidor dono do id). Revogar ou trocar um token derruba quem entrou
  com ele nos dois servidores.
- `ApiChannel` (`App.api.obsWebSocket`; o WebSocket e o HTTP também, por dentro): um servidor como
  a tela o vê: ligado, porta, endereço, status ("Porta 4600 em uso" sem derrubar o app, "Ligado ·
  2 conectados" contando os clientes do seu protocolo). Mudar pede ao `ApiController`, que grava e
  manda o canal reiniciar; nenhuma porta pode ser a de outro canal (`ApiSettings::acceptsPort`), e
  um canal parado por porta em uso ou sem token tenta de novo quando outro muda. Servidor novo =
  um campo de ligar e um de porta no `ApiSettings` e um `ApiChannel` no `ApiController`.
- `src/api/obsws/` (prefixo `ObsWs`): o obs-websocket 5. `ObsWebSocketServer` é o transporte
  (Hello com desafio, Identify com a senha = token principal ou extra por
  `ApiTokenRegistry::authenticateDerived`, que compara com o secret salgado preparado no
  `listen` por `prepareDerived`, sem ler o cofre a cada Identify; limites, inclusive de lotes em
  andamento, e ping; os utilitários de socket são os do
  `ApiSocketTools`, compartilhados com o `WebSocketApiServer`). `ObsWsAuth` faz o desafio
  (SHA-256 + base64), `ObsWsMessages` monta e valida as mensagens (códigos de fechamento em
  `ObsWsCodes.h`). `ObsWsRequests` é a tabela `requestType` → permissão + handler, com os grupos
  `ObsWsGeneralRequests`, `ObsWsSceneRequests` (cenas = inputs, pelas funções do `ApiFunctions`),
  `ObsWsTransitionRequests` (transições = os botões do `TransitionsController`),
  `ObsWsOutputRequests` e `ObsWsAudioRequests` (entradas = canais do `AudioModel`); pedido novo =
  uma linha no grupo. `ObsWsNames` dá nomes únicos e UUIDs v5 estáveis. `ObsWsEvents` traduz os
  eventos do `ApiState` e do `AudioModel`; `ObsWsBatch` roda os lotes (Sleep sem travar o laço).

## Assistente de IA (em desenvolvimento)

Proposta e decisões: [ASSISTENTE.md](ASSISTENTE.md). A IA só escolhe ferramentas; quem executa
são as funções da API, e o que vai ao ar espera o operador.

- `src/assistant/ActionCatalog`: as ações que o assistente pode pedir. Cada uma aponta para uma
  função de `ApiFunctions` (a validação e a regra continuam lá) e acrescenta o formato dos
  parâmetros, para a ferramenta da IA com esquema estrito, e o nível de risco (`ActionRisk`:
  lê, prepara, navega, vai ao ar, para). `available()` corta as ações cujas funções não existem
  neste app. Ação nova: uma linha no catálogo e um teste em `tst_assistantcatalog`.
- `AiClient`: a porta para a IA, num formato que não depende do fornecedor (`AiRequest`,
  `AiTurn`, `AiReply`). A conversa só cresce: o estado do 4clip vai preso ao turno em que foi lido
  e a resposta da IA volta como chegou (`AiTurn::raw`, com o thinking assinado). Os testes usam
  `tests/FakeAiClient.h`.
- `ClaudeAiClient` + `ClaudeMessages`: a API Messages da Claude por HTTPS (sem SDK em C++).
  `ClaudeMessages` monta o corpo e lê a resposta sem rede: Claude Opus 5.5, thinking adaptativo
  com `block_binding: drop_block`, `fallbacks: "default"`, cache automático do prefixo, sem
  `tool_choice` forçado. Erros HTTP viram texto para o operador (chave recusada, limite,
  sobrecarga). `ClaudeAiClient` manda com tempo limite (45 s) e um pedido por vez.
  Testes com `tests/FakeClaudeServer.h`.
- `AssistantKey`: a chave de API da Anthropic no cofre do sistema (`SecretStore`).
- `AssistantSettingsController` (`App.assistantSettings`): Configurações › Assistente. Ligado
  (beta, desligado por padrão, `assistant/enabled` no QSettings) e a chave (só mascarada no QML).
- `AppControllerAssistant.cpp` monta tudo depois da API: o assistente executa por
  `ApiController::functions()` e lê o `ApiState`; o `ClaudeAiClient` lê a chave a cada pedido.
- QML: `AssistantRail` (trilho à direita com o botão ✦ e o selo de cartão pendente),
  `AssistantWindow` (o chat), `AssistantMessageView` (cada mensagem e cartão pelo `kind`) e
  `AssistantSettingsPage`. O chat é uma **janela própria** sem moldura, sempre acima da
  principal: os monitores são `VideoSurface` (janelas nativas) e cobririam um painel QML; uma
  `ModalTracker` resolveria trocando o vídeo ao vivo por miniatura, o que não serve no ar.
  `--open=assistant` abre o chat (capturas).
- `AssistantCalls`: as ferramentas de uma resposta. Roda direto o que lê, prepara ou navega; para
  no primeiro cartão (confirmação de ação que vai ao ar ou para, escolha do `ask_choice`).
  Sem permissão ou com input que não existe, falha sem mostrar cartão.
- `AssistantController` (controlador): a conversa e as idas e voltas com a IA, no máximo
  `MaxRoundsPerRequest` por pedido. Falha ou recusa da IA mostra um aviso e volta a conversa ao
  último ponto estável. O estado vai junto em cada pedido, sem endereço, portas e URLs
  (`AssistantPrompt::context`).
- `AssistantMessagesModel`: as mensagens e os cartões para o QML (papel `kind`).

## Webhooks

Para quem integra: [WEBHOOKS.md](WEBHOOKS.md). Por dentro (`src/webhooks/`):

- `Webhook` (domínio): destino, método, eventos, tentativas, intervalo, tempo limite, pausa
  automática, cabeçalhos extras; `toMap`/`fromMap` e `problem()` (URL só http/https e sem
  usuário:senha, eventos do catálogo, cabeçalhos sem CR/LF e sem Content-Type/User-Agent/X-4clip-*).
- `WebhookStore`: a lista no QSettings do computador ("webhooks/list", sem segredos);
  `WebhookSecrets`: segredo HMAC (`whsec_`, 32 bytes de `QRandomGenerator::system`) e valores dos
  cabeçalhos no `SecretStore` (`webhooks/<id>/secret`, `webhooks/<id>/header/<n>`). Os segredos
  são lidos ao carregar e ficam em memória: o envio (thread da interface) não espera o cofre.
- `WebhookEvents`: eventos do próprio 4clip (nome técnico, grupo, rótulo, quando, exemplo).
  Evento novo = uma linha na tabela + quem o emite. `WebhookCatalog` é o catálogo da tela: os do
  4clip mais os declarados pelos plugins ativos; `hymn.changed`/`bible.changed` aparecem
  desligados ("Nenhum plugin ativo publica") enquanto nenhum plugin ativo os declara, e um
  evento assinado de plugin desativado continua no webhook, marcado como indisponível.
- `WebhookEventSource`: um sinal com todos os eventos. `SwitcherWebhookEvents` traduz os eventos
  do `ApiState` (a mesma detecção de mudança da API; compara só ids; a transição do
  `input.program`, tipo, nome do botão e duração, vem do `SwitcherController`), `OutputWebhookEvents` segue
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
- `WebhookDeliveryLog`: `DeliveryHistory` (JSON em AppDataLocation/webhooks/; com FOURCLIP_SETTINGS,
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

- `src/plugins/api/` é o contrato (`FourclipPlugin`, `PluginHost`, tipos simples). O alvo CMake
  `fourclip_plugin_api` só expõe isso; plugins em `plugins/` linkam só nele, nunca no resto do 4clip.
- `src/plugins/host/` tem o `PluginRegistry` (App.plugins: ativar em Configurações › Plugins,
  tipos para o "Adicionar input", ações, janelas) e o `PluginContext` (o host de cada plugin,
  com escopo de inputs, segredos `plugin/<id>/` e pasta própria). O que o QML lê dos tipos de
  input (`inputTypes`, `inputType`, `windows`, `inputInfo`, `newDraft`) fica em
  `PluginRegistryInputTypes.cpp`, como o `AppControllerPlugins.cpp` faz com o `AppController`;
  o `PluginRegistry.cpp` ficou com 364 linhas de código. A classe continua grande: na próxima
  mudança, tire uma parte para um colaborador, como `PluginDraftRequests` e `PluginEventRules`
  (candidatos: `watchInputs`/`ownerOf*`, ou ligar `draftFrame`/`draftTarget` dentro do
  `PluginDraftRequests`).
- Pasta própria dos plugins do 4clip: `AppPaths::dataFolder("plugins")` (src/app/AppPaths, que
  também dá as pastas dos webhooks e da nuvem). Com `FOURCLIP_SETTINGS=arquivo.ini`, ela fica ao lado
  do .ini (cache e conta do Meu Hinário, quadros, quadros da prévia): quem roda com FOURCLIP_SETTINGS
  não vê o cache nem o login da pasta normal. Os plugins instalados
  (`ExternalPluginsController::defaultRoot`) continuam na pasta de sempre.
- Input de plugin é `InputKind::Plugin` com `settings` {plugin, type, state}. O plugin guarda
  o estado (`setInputState`, sem recriar a fonte) e entrega um quadro, que o motor troca na mesma
  fonte (no `ObsEngine` uma `ObsFrameSource`, ver "Imagens paradas sem PNG"): em memória
  (`setInputFrameImage`, com `acceptsFrameImages`, que é `Engine::supportsFrameImages`: a libobs
  sim, o motor simulado não) ou em arquivo (`setInputFrame`, plugins em outro processo e o motor
  simulado), ou uma página web (`setInputWebPage`, só `http://127.0.0.1:<porta>/` com a permissão
  `localServer` e motor com `showsWebPages`), que o motor põe por cima da imagem
  (`Engine::setInputWebPage`). Desativar o plugin volta os inputs ao quadro.
  Plugin ausente: o input fica intacto no preset e o cartão avisa.
- Quadro e página saem na **resolução do projeto** (`PluginHost::frameSize`, do
  `VideoSettingsController` pelo `PluginRegistry::setFrameSize`; mudou, o plugin recebe
  `FourclipPlugin::frameSizeChanged` e redesenha). O motor estica o quadro (`LayerFit::Fill`)
  e encaixa a página inteira (`LayerFit::Whole`): um quadro 1920×1080 fixo saía ampliado
  (borrado) num projeto 4K e deformado num de outra proporção. O `plugincommon::SlideOutput`
  (Meu Hinário e Bíblia) desenha no `frameSize` e pede a página de novo quando ele muda.
- Input de plugin que anda em telas (Hinário) informa a posição (`PluginHost::setInputPosition`,
  nos papéis de sequência do `InputModel`): a barra sob o preview e o program (`MediaController`,
  `MediaTransport.qml`) mostra ‹ 3 / 17 › como em Slides e manda as setas às ações próxima/anterior
  do tipo (`PluginActions::step`).
- Ações de plugin entram em atalhos (`Shortcut::Action::PluginAction`, chave "plugin:<id>")
  e gatilhos (`Trigger::Action::PluginAction`) pela interface `PluginActions`. As setas → / ←
  valem para o input de plugin no ar (program ou, se o program não tem itens, overlay). A regra
  mora em `ItemStep` (src/controllers), usada pelo `ShortcutRunner` e pela API
  (`NextItem`/`PreviousItem`, com ou sem `input`). **Reiniciar** (`ItemStep::Move::First`: tecla
  Home, `Shortcut::Action::FirstItem`, API `FirstItem`) segue a mesma regra: input de plugin roda
  `InputType::firstAction` (`PluginActions::first`); Lista e Slides voltam ao primeiro item por
  `MediaController::first` (`stepSequence` com `-posição`; a Lista já no primeiro recomeça o
  item). O botão ⏮ fica ao lado das setas no cartão (`SequenceControls`, ações do cartão do
  plugin), na barra sob os monitores (`MediaTransport`) e nos controles do Hinário.
- Ações com parâmetros (só pela API: `Action::parameters` não vazio as tira de atalhos e
  gatilhos) chegam por `FourclipPlugin::runActionWith`; consultas que só devolvem dados (busca do
  Meu Hinário) por `FourclipPlugin::query(id, parâmetros)` → mapa ou nullopt (padrão: nullopt),
  via `PluginRegistry::query` (o primeiro plugin ativo que responde); estado público por
  `PluginHost::publishState(chave, mapa)` (o `PluginContext` guarda, o `PluginRegistry::apiStates`
  junta e avisa `apiStatesChanged`; vai para o `state` da API). Os três foram acrescentados sem
  mudar `ApiVersion`: o padrão recusa.
- Eventos de plugin: declarados em `Manifest::events` e publicados com
  `PluginHost::publishEvent` (o `PluginContext` recusa nome não declarado, nome do 4clip
  (`Services::isReservedEvent`) e dado que não vira JSON; formato do nome em `core/EventName`,
  o mesmo dos webhooks; o `PluginRegistry` só aceita de plugin ativo e dono do nome, regras em
  `PluginEventRules`). O `PluginEventBridge` (src/app) leva os declarados ao catálogo dos
  webhooks e cada evento publicado aos webhooks (`WebhookController::publishExternal`) e à API
  (`ApiState::publishExternal`, com o nome declarado).
- O primeiro plugin, Meu Hinário, está em `plugins/meuhinario/` ([MEU-HINARIO.md](plugins/MEU-HINARIO.md)).
- O plugin Bíblia está em `plugins/biblia/` ([BIBLIA.md](plugins/BIBLIA.md)): `domain/`
  (`biblia_domain`), `library/` (`biblia_library`), `app/` e `qml/` (`biblia_plugin`, módulo QML
  `FourclipBiblia`, ligado ao `fourclip` com `biblia_pluginplugin`). Só depende de `fourclip_plugin_api` e de
  `plugins/common`; começa desligado.
- O plugin Placar está em `plugins/placar/` ([PLACAR.md](plugins/PLACAR.md); resumo em "Placar
  (plugin)" abaixo). Começa desligado como os outros (até a 0.1.2 começava ativo por causa
  do modelo "Evento esportivo", removido; sem migração, quem quiser o liga em Configurações ›
  Plugins). O mecanismo
  `PluginRegistry::Source::firstRun` (`FirstRun::Active`) continua, sem nenhum plugin interno usando.
- Biblioteca comum dos plugins que vêm com o 4clip: `plugins/common/` (namespace
  `fourclip::plugincommon`), em dois alvos estáticos. `fourclipplugin_render` (só QtCore/QtGui): estilo do
  painel (`PanelStyle`: `Appearance`, `PresentationSetting`), `Slide`, desenho em QPainter
  (`SlideRenderer` e auxiliares), mensagem `state` do `panel.html` (`PanelMessage`) e
  `SearchText::normalize` da busca local. `fourclipplugin_common` (liga o render, `fourclip_plugin_api`,
  QtNetwork e QtWebSockets): transporte HTTP (`ApiTransport`, `NetworkTransport`, com cabeçalhos
  da resposta e o produto no User-Agent), `JsonFile` atômico, saída da tela do input
  (`FrameFiles` grava os PNG, `FrameWriter` desenha letras e grava com ele, `FrameRenderQueue`
  desenha fora da thread do Qt, `PanelServer`, `SlideOutput`), o input em que uma ação age (`targetInput`: o pedido, o do plugin no ar ou o
  primeiro da grade; Placar e Bíblia) e o `panel.html` como recurso
  `:/plugincommon/panel.html`; log em `fourclip.plugin.common`. `fourclipplugin_testsupport` (INTERFACE)
  traz `FakeTransport` e `FakeHost` aos testes dos plugins. O Meu Hinário usa esses tipos por
  declarações `using` (`PanelAliases.h`, `TransportAliases.h`, `OutputAliases.h`). Testes
  `tst_pc_*`.
- **Plugins instalados** (pacote `.4clipplugin`, processo separado): bibliotecas próprias, sem QML
  nem dependência do fourclipui: `src/plugins/packages` (zip seguro, manifesto, hash, assinatura
  ed25519, instalação lado a lado), `src/plugins/external` + `src/plugins/remote` (`ExternalPlugin`,
  um `FourclipPlugin` que roda o executável e fala por Qt Remote Objects), `src/plugins/sdk` (lado do
  plugin) e `src/plugins/store` (cliente da loja). Pela ponte (`HostBridge` + `BridgeRules`)
  passam também a página web (`setInputWebPage`, só `http://127.0.0.1` na porta que a
  `PluginSession` reservou com `LocalServerPort` e passou em `FOURCLIP_PLUGIN_PORT`), o QML do pacote
  (`PackageQml`: só `<pacote>/qml/`, importações QtQuick/Controls/Layouts/FourclipUi, sem `qmldir`) e
  o controlador do plugin, que chega como réplica dinâmica por uma segunda conexão do canal
  (`PluginChannel` com o papel "controllers", `ControllerLink` no 4clip, `ControllerHost` no SDK).
  O cartão do plugin instalado mostra a página de configuração do pacote (`PluginSettingsLoader`).
  A ponte com o 4clip fica em `src/plugins/ui` (dentro do fourclipui):
  - `ExternalPluginsController` (App.externalPlugins): carrega os instalados no `PluginRegistry`
    (origem `External`, problema vindo de fora) **antes** do `activateSaved()` (main.cpp), instala de
    arquivo com prévia (`PackagePreview`: permissões em linguagem simples por `PluginPermissions`,
    assinatura), desinstala, troca de versão só com o plugin fora do program e dos overlays
    (versão pendente, "Atualização pronta"; `applyPendingVersions` ligado ao switcher e aos
    overlays) e volta à versão anterior. "Instalar" recebe o digest da prévia e recusa se o
    arquivo mudou desde então. Um pacote com o id de um plugin do 4clip nunca mexe nele no
    registro (só no disco). Os cartões usam `ExternalPluginModel` (`model`), que só avisa os
    papéis que mudaram: o cartão de um plugin que reinicia não é recriado. Opção de
    desenvolvedor `plugins/allowUnsigned`: sem ela, pacote sem assinatura não instala nem roda.
    `ExternalPluginSet` cria os `ExternalPlugin` e os troca no registro; `PluginInstallation` junta a pasta e o verificador (`TrustedPluginKeys`:
    chaves embutidas + `plugins/trustedKeys` = ["<keyId>:<base64>"]).
  - `PluginStoreController` (App.pluginStore): endereço `plugins/storeUrl` (vazio = loja não
    configurada), catálogo mesclado com os instalados (`StoreListing`: disponível, instalado,
    atualização pronta, atualização, recolhido, incompatível), detalhes (`StoreDetailsView`) e
    instalar/atualizar da loja com assinatura sempre obrigatória (`StorePackageCheck`, contra o
    catálogo do início do download). Atualização que pede permissão nova não instala sozinha:
    `confirmationNeeded(arquivo)` abre o `PluginInstallDialog`.
  - Pasta dos pacotes: `AppDataLocation/plugin-packages/<id>/<versão>/` (dados do plugin continuam
    em `AppDataLocation/plugins/<id>`). `FOURCLIP_PLUGIN_PACKAGES_DIR=<pasta>` aponta outra (capturas e
    testes). Testes: `tst_externalplugins`, `tst_pluginstore` (loja falsa em 127.0.0.1) e os
    `tst_pkg_*`, `tst_ext_*`, `tst_store_*` das bibliotecas.

## Placar (plugin)

Desenho e estado em [plugins/PLACAR.md](plugins/PLACAR.md). Em resumo:

- Fora do 4clip desde a 0.2.2: o código e os testes ficam, mas o `main.cpp` não registra o plugin
  nem o `fourclip` liga com ele; volta pela loja como plugin instalável ([LOJA.md](plugins/LOJA.md)).
- Plugin em `plugins/placar/`: `domain/` (`placar_domain`,
  só QtCore/QtGui: esportes e regras, partida, relógio, Desfazer, serialização e desenho em
  `QImage`), `app/` e `qml/` (`placar_plugin`, módulo QML `FourclipPlacar`, ligado ao `fourclip` com
  `placar_pluginplugin`) e `resources/scoreboard.html`. Só depende de `fourclip_plugin_api` e de
  `plugins/common` (`PanelServer` com o caminho `/sb/`, `FrameFiles`, `targetInput`).
- Tipo de input "Placar" (`scoreboard`): **um jogo por preset**, mostrado por todos os inputs
  Placar (cada um com o seu visual: barra no topo ou tela cheia). O jogo é repetido no estado de
  cada input; vale o de maior `revision`. O `MatchHub` é o núcleo: a cada mudança grava o estado
  nos inputs, redesenha (página e PNG), atualiza o cartão, publica `state.scoreboard`, o evento
  `scoreboard.changed` (pontos, período, times, zerar, desfazer) e o `recovery.json` local. A
  saída (`ScoreboardOutput`) e a retomada (`ResumeFlow`) chegam prontas pelo construtor
  (`MatchHub::Parts`, montadas pelo `PlacarPlugin`).
- Relógio dentro da página (`performance.now()`, ancorado na hora do sistema `clock.at` em que o
  tempo foi medido), sem mensagem por segundo; sem obs-browser, um PNG por segundo só com o
  relógio correndo (`ClockTicker`).
- "No ar agora" da janela Placar: `PluginHost::inputsLive` (program e overlays, sem o preview;
  `AppController::inputsLive`, também usado na troca de versão dos plugins instalados).
- Ações `placar.*` em atalhos, gatilhos e na API (`PluginAction`), todas `remote` menos
  `placar.openWindow`; nenhuma é `next`/`previous` (as setas não mexem no placar).
- Ao abrir um preset, o relógio volta pausado e o `ResumeNotice` oferece o placar mais novo
  gravado neste computador ou continuar/pôr o tempo parado (somar no progressivo, descontar no
  regressivo).
- Serve a gincanas e campeonatos da igreja; nenhum modelo de preset traz o placar (o modelo
  "Evento esportivo" saiu quando o 4clip passou a focar em igrejas).

## Boas-vindas e tour do primeiro evento

Mockups: `design/mockup/Onboarding.dc.html` (cinco slides) e `OnboardingTour.dc.html` (nove passos).

- **`OnboardingController`** (`App.onboarding`): preferências deste computador (QSettings, como
  `App.preferences`): "Mostrar ao abrir o 4clip" (`showOnStartup`, ligado de início),
  boas-vindas já vistas e `tourCompleted` (o link "Fazer o tour" da tela de presets fica em
  destaque até lá). `welcomeAtStartup()` decide se as boas-vindas aparecem ao
  abrir (sempre na primeira vez; depois, com a caixa marcada); elas vêm antes da tela de
  presets. `showWelcome()` (Configurações › Geral) pede à janela principal que as mostre.
- **`TourController`** (`App.tour`): passo atual, tipo (`InfoStep`, `ActionStep`, `FinalStep`),
  alvo destacado e `start` / `next` / `back` / `leave` / `finish` / `openLink`. Os links do
  último passo (`openLink`) saem do treino antes de pedir a página de Configurações: o que o
  operador configurar vai para o preset dele, não para o de treino. Recusa de `start` sai por
  `refused`, e a janela principal fecha o diálogo que pediu o tour para o aviso aparecer. A tabela dos passos (tipo,
  alvo, tipo sugerido ao diálogo "Adicionar input" e se o input novo vai ao preview) fica em
  `TourSteps.cpp`; os textos, em `qml/TourStepTexts.qml` (idioma ao vivo, com os da faixa
  `TourDialogHint` dentro do diálogo, por dica: `addInputHint`). `suggestedKind` e
  `newToPreview` (sinal `draftHintChanged`) fazem o diálogo abrir já em Câmera ou em Título e,
  no passo do título, sem mandar o título ao preview (o interruptor fica travado desligado): a
  câmera continua lá e o CUT do passo seguinte a põe no ar. Quem manda o input novo ao preview é o `InputsController::add`
  (campo `toPreview` do rascunho), não o QML. Todo passo de ação por fazer tem "Fazer por mim"
  (`canDoForMe`, com sinal próprio, `doForMe`): o `TourRehearsal` faz a ação de verdade e o tour
  avança pelo caminho normal. Durante uma transição (`TourRehearsal::canPlay`) o botão some.
- **`TourDialogGuide`** (funções puras, como `TourSteps`; o enum `Hint` e o valor `tourGuide`
  vão ao QML): o que o diálogo "Adicionar input" destaca em cada passo, pela ordem do
  formulário: o tipo no trilho (`ChooseKind`), a fonte (`FillSource`: a câmera, o texto do
  título), o nome, só se estiver vazio (`NameInput`), e o botão "Adicionar input" (`Confirm`).
  Usa `InputDraft::validateSource`/`validate` para saber o que já está bom. Os passos com
  diálogo e o tipo que cada um pede vêm de `TourSteps::suggestedKind` (uma tabela só). O QML
  pergunta por `TourController::addInputHint(draft)` (vazio fora do tour e nos passos sem
  diálogo) e lê `suggestedKind` no mesmo binding para ele se refazer com o passo e as câmeras.
- **Sem câmera ligada** (`TourCameras`, que guarda a resposta do motor e só pergunta de novo
  quando o tour começa e quando o diálogo "Adicionar input" abre, `refreshCameras`): a captura
  de tela faz o papel da câmera. O critério fica só em `TourSteps` (`Cameras`, `cameraKinds`,
  `countsAsCamera`, `cameraKind`, `suggestedKind(step, cameras)`): o diálogo já abre em Captura
  de tela e a dica pede ela, o `TourProgress` aceita a tela nos passos da câmera, o
  `TourRehearsal` ("Fazer por mim") adiciona a captura da primeira tela, e os cartões dos passos
  falam da captura de tela (`cameraMissing`, textos `withoutCamera` do `TourStepTexts`). Com
  câmera ligada, uma captura de tela não cumpre os passos da câmera.
- **`TourProgress`**: o que o operador já fez, lido dos sinais reais: `InputModel` (câmera e
  título adicionados; sem câmera ligada, a captura de tela vale como a câmera, também no
  preview e no program), `SwitcherController` (câmera no preview, câmera no program) e
  `OverlayController` (título no overlay 1). Ação feita fica feita: voltar não desfaz, e uma
  ação feita antes da hora pula o passo dela. Pôr a câmera direto no program cumpre também o
  passo do preview (`TourSteps::implied`).
- **Modo treino** (`TrainingSession` + `TrainingMode`, `App.training`): o tour só começa com
  nada no ar (`OnAirWatch`). Ele salva o preset aberto (se tem arquivo e o salvamento
  automático está ligado: fechar o 4clip no meio do tour não perde nada), guarda o projeto e o
  caminho dele, liga o
  `TrainingMode` e abre `makeTrainingProject()` ("Treino · primeiro evento") só na memória por
  `PresetsController::reopen` (sem arquivo, sem salvamento automático, fora dos recentes, sem
  `opened`). Ao sair, devolve o projeto como estava (alterações não salvas inclusas) com o
  caminho dele; sem caminho, a tela de presets aparece. Trocar de preset no meio do tour
  (abrir um, começar de um modelo, link fourclip://) encerra o treino nele: o
  `PresetsController::aboutToReplace` chega ao `TourController::abandon` antes de o projeto
  novo entrar, e o `preset.loaded` dele sai normalmente. O nome do preset de treino acompanha
  a troca de idioma (`TrainingSession::retranslate`). Ao sair, o projeto devolvido só abre as
  câmeras dele depois de as do treino pararem (ver "Fontes que seguram algo exclusivo"): a
  mesma câmera parando e abrindo ao mesmo tempo derrubava o app ao encerrar o tour.
- **O que o modo treino desliga** (regra no C++, cada controlador pergunta ao `TrainingMode`
  na hora de ligar; toda recusa sai por `TrainingMode::refused`, um aviso só, ligado ao
  `showNotice`; o modo chega por `setTrainingMode`, opcional): `OutputController` (gravar, transmitir, telão em tela cheia),
  `MultiCorderController`, `ReplayController` (o buffer para e volta sozinho depois; salvar
  recusa), `ExternalOutputController` (nenhuma saída liga; desligar vale) e
  `WebhookController` (nenhum evento sai; "Enviar teste" vale) e `PresetsController` (salvar e
  "Salvar como" recusam; o salvamento automático para). O Cmd+S fica desligado no treino. O QML só lê
  `App.training.active` para desligar os botões; o motivo ("Desligado no modo treino") vai
  para o leitor de tela, não como legenda (ela alargava os botões e cortava o relógio).
- **QML:** `WelcomeDialog` (slides `WelcomeArt*` desenhados em QML, setas trocam, Esc e
  "Pular apresentação" fecham),
  `TourOverlay` (véu de quatro retângulos em volta do recorte: o clique no alvo passa, o resto
  fica bloqueado; liga `ModalState.videoCovered` para as janelas nativas de vídeo não ficarem
  por cima, sem contar como diálogo: os atalhos do switcher seguem valendo; Tab circula só
  pelos botões do cartão; enquanto um diálogo aponta o passo, `TourTargets.dialogSpotlight`, o
  contorno `TourRing` e o cartão somem e o véu fica; outros popups não escondem nada),
  `TourSpotlight` (diálogos são `Popup` e ficam acima do `TourOverlay`: cada diálogo que o tour
  usa desenha o próprio destaque, escurecimento leve e `TourRing` em volta do controle, sem
  `MouseArea`, sem bloquear cliques; o véu e o escurecimento são o mesmo `TourCutout`, e o
  recorte com folga vem de `TourTargets.holeIn`; no "Adicionar input" quem liga dica, alvos
  `addInput.kind/source/name/confirm` e destaque é o `AddInputTour`, e o texto vai na faixa
  `TourDialogHint`),
  `TourCard` (posição: à direita do alvo, à esquerda, acima ou abaixo; sem alvo, no centro) e
  `TourTarget { name; item }`, declarado ao lado do elemento real, que se registra no singleton
  `TourTargets` (`topBar` e `footerBar` não são passos: o véu usa para pôr a faixa do modo
  treino abaixo da barra de cima ou, se ali ela cobrir o recorte ou o cartão, acima do
  rodapé). `OnboardingLayer` junta o véu, as boas-vindas e o `OnboardingConnections`,
  que liga os sinais à janela principal. Capturas:
  `--open=welcome[:1-5]` e `--open=tour[:1-9]`; no tour, `TourController::showStep` pede ao
  `TourRehearsal` as ações dos passos anteriores, feitas pelos mesmos controladores da tela
  (câmera e título de exemplo, câmera no preview e no program, título no Overlay 1), para o
  passo aparecer como no meio do tour. O mesmo `TourRehearsal` atende o "Fazer por mim"; ele
  usa a primeira câmera e o primeiro título da grade (`InputModel::firstOfKind`), tenha o
  operador ou o 4clip os adicionado, e adiciona um de exemplo se o operador apagou o dele.

## Assinatura

Desenho e decisões em [LICENCA-DESENHO.md](LICENCA-DESENHO.md); servidor no repositório
`4clip/conta` (Laravel). No app, tudo em `src/licensing/`, sem regra no QML nem no motor:

- `LicenseDocument::verify`: licença `base64url(JSON).base64url(assinatura Ed25519)` conferida com
  as chaves públicas do build (`LicenseKeys`, CMake `FOURCLIP_LICENSE_PUBLIC_KEYS`). Sem chave no build
  (desenvolvimento, quem compila o código aberto), `App.license.enabled` é falso e nada é conferido.
- `LicenseVerdict::of`: regra pura de abertura e avisos (última semana, carência, 30 dias sem internet).
- `LicenseClock`: maior hora já vista (relógio e servidor), gravada com a licença: atrasar o relógio
  não estende a licença.
- `LicenseController`: decide o bloqueio **só na abertura**; depois que o switcher abriu, nada fecha
  até o 4clip fechar. Renova a licença ao abrir e a cada 6 h. Token da conta no `SecretStore`
  (`license/token`); licença e marca de hora em `licensing/license.json` (`FileLicenseStorage`).
- `HttpLicenseServer`: API `/api/v1` do 4clip-conta (endereço no CMake `FOURCLIP_LICENSE_SERVER_URL` ou na
  variável `FOURCLIP_LICENSE_SERVER`). `AccountLogin`: login por código no navegador (device flow)
  e troca do link da conta (`redeem`).
- Link `fourclip://signin?code=<código>` (botão "Abrir o 4clip" da conta): chega pelo mesmo
  `IncomingLinks`; no `main.cpp` o `LicenseController::openSignInLink` olha o link antes do
  `PresetLinkController`. `SignInLink` valida a URL (só `fourclip://signin` e código hexadecimal de
  32 a 128 caracteres). O código é de uso único e vence em 5 minutos; `AccountLogin::redeem` troca
  o código pelo token em `POST /api/v1/sign-in-links/token` e o resto é o login de sempre: token no
  cofre e pedido de licença, com o mesmo limite de computadores e de trocas. Link nunca troca a conta
  em uso: com token guardado ele só traz a janela para frente (`activationRequested`).
- Telas: `LicenseGateScreen` (cobre tudo na abertura quando bloqueado), `LicenseBanner` (aviso no
  topo) e Configurações › Assinatura (`LicenseSettingsPage`), fiéis a `design/mockup/License.dc.html`.
- Sai do computador só o hash do identificador do sistema (`MachineIdentity`), o nome do computador e
  a versão do 4clip.
- Ainda não: cofre de segredos no Windows e no Linux (o token fica só na memória: depois de reabrir,
  vale a licença guardada até os 30 dias e o operador entra de novo); a API local, o MIDI e os
  atalhos não passam pela tela de assinatura.

## Build e distribuição

Detalhes em [BUILD.md](BUILD.md). O empacotamento não muda as camadas: só build, scripts em
`tools/` e workflows em `.github/workflows/`.

- **GitHub Actions:** `.github/workflows/build.yml` tem um job por sistema (`linux` e `windows`
  sempre; `macos` só no "Run workflow", em tag e em commit com `[mac]`) e também é chamado pelo
  `.github/workflows/release.yml` (tag `v*`), que publica a release com os três pacotes.
- **macOS (Apple Silicon):** o job `macos` gera `4clip-macOS-arm64.dmg`
  com o preset `macos-release` (Release, libobs e fonte de navegador do OBS.app oficial, Qt
  6.12.0 do instalador oficial, OpenSSL 3.5 estática de `tools/build-openssl-macos.sh`).
  `tools/package-macos.sh` faz macdeployqt, tira estilos e módulos QML do Qt que o 4clip não
  carrega e a fatia x86_64 dos binários universais, tira os rpaths absolutos, assina ad-hoc e
  cria o DMG (LZMA); `tools/smoke-macos.sh` abre o app de dentro do DMG (motor simulado e libobs) e confere
  que só bibliotecas do sistema ou do pacote foram carregadas.
- **Mínimo de sistema:** macOS 14.4, o mínimo do Qt 6.12 (`LSMinimumSystemVersion` no
  `cmake/Info.plist.in`).
- **Avisos de terceiros:** `fourclip_find_qt_sbom_dir` acha os SBOMs do Qt também em `<prefixo>/sbom`
  (layout do instalador oficial), além do `share/qt/sbom` do Homebrew.
- **Gatekeeper:** o app não é notarizado; o texto da primeira abertura para o site fica em
  [INSTALAR-MACOS.md](INSTALAR-MACOS.md).

### Identidade do app

O nome é **4clip** (namespace C++ `fourclip`). O que viaja ou fica gravado com esse nome:

- Bundle id e nome do `.desktop`: `io.fourclip.studio` (`resources/linux/io.fourclip.studio.desktop`);
  executável `4clip.app`/`4clip.exe`, e `fourclip` (minúsculo) no Linux.
- Módulos QML: `FourclipUi` (o app) e `FourclipMeuHinario`, `FourclipBiblia`, `FourclipPlacar` (plugins), com
  `Q_IMPORT_QML_PLUGIN(4clip…Plugin)` no `main.cpp`.
- Tradução: `i18n/fourclip_en.ts`, carregada como `fourclip_en.qm` (`LanguageController::FilePrefix`).
- QSettings com organização e app "4clip"; cofre com o serviço "4clip" (Keychain e Secret Service)
  e itens `4clip/<chave>` no Gerenciador de Credenciais do Windows; esquema libsecret
  `io.fourclip.studio.Secret`.
- Arquivos: presets `.4clip` (chave raiz `"fourclip"`), pacotes de plugin `.4clipplugin`, ids de plugin
  `io.fourclip.<plugin>` (os do Meu Hinário ficam `br.com.meuhinario*`).
- Rede: links `fourclip://`, anúncio mDNS `_fourclip._tcp`, cabeçalhos de webhook `X-4clip-*`, categorias
  de log `fourclip.*`.
- Downloads: `4clip-macOS-arm64.dmg`, `4clip-Windows-x64.zip`, `4clip-Linux-x86_64.AppImage`
  (ver [BUILD.md](BUILD.md)). Site em `https://4clip.io`; o domínio `fourclip.io` ainda não
  está em uso.

### O que muda por sistema na libobs (`src/obs`)

Regra de negócio nenhuma muda: só nomes de fontes e encoders, onde ficam os arquivos da libobs no
pacote e como a libobs desenha nas janelas do Qt.

- `ObsPlatformNames.h`: o único `#if` de sistema dos nomes (entrada de áudio, captura de tela,
  câmeras, H.264 de hardware, fonte dos títulos, configuração com o id da câmera). Um bloco por
  sistema: Windows, Linux e, no `#else`, macOS. Sistema novo acrescenta um bloco.
- `ObsPlatform.h`: pastas da libobs no pacote, módulo gráfico, arquivos de um plugin e as
  configurações de captura de tela e de resolução da câmera. Uma implementação por sistema
  (`ObsPlatformMac.cpp`, `ObsPlatformLinux.cpp`, `ObsPlatformWindows.cpp`), escolhida no
  `CMakeLists.txt`. No Windows, a pasta de dados que a libobs não acha sozinha (`data/libobs`).
- `PlatformDevices.h`: câmeras e telas. `MacDevices.cpp` (AVFoundation e CoreGraphics);
  `LinuxDevices.cpp` e `WindowsDevices.cpp` leem as listas dos próprios plugins por
  `obs_get_source_properties`, sem criar fonte (`v4l2_input` "device_id", `xshm_input_v2`
  "screen"; `video_device_id` do win-dshow, `monitor_id` do win-capture).
- `ObsGpuQueries.h`: consultas de tempo da GPU do medidor (`ObsGpuProfiler`).
  `ObsGpuQueriesGl.cpp` no OpenGL (macOS e Linux); `ObsGpuQueriesNone.cpp` no Direct3D 11 do
  Windows, onde o medidor não mede.
- `ObsWindowSystem`: o que a libobs precisa do sistema de janelas. No Linux ela desenha por EGL no
  X11 e recebe a conexão do Qt com o servidor X (`obs_set_nix_platform_display`) antes de iniciar;
  sem pedido do usuário em `QT_QPA_PLATFORM`, o 4clip abre no xcb (no Wayland, pelo XWayland).

### Linux (x86_64)

- **Workflow:** job `linux` do `build.yml` (Ubuntu 22.04, GCC 12, Qt 6.12.0 pelo
  aqtinstall) compila com a libobs, roda o ctest, compila também sem a libobs, monta
  `4clip-Linux-x86_64.AppImage` e faz o teste de fumaça.
- **libobs:** `tools/fetch-libobs-linux.sh` compila do código a mesma versão do macOS (lida do
  `tools/fetch-libobs.sh`), sem a interface do OBS, sem navegador, sem obs-websocket, num prefixo
  (`external/obs-linux`, `FOURCLIP_OBS_PREFIX`). O 22.04 não tem o FFmpeg 8 nem o mbedTLS 3 que ela
  pede: os dois são compilados no mesmo prefixo (FFmpeg sem `--enable-gpl`). Downloads com soma
  SHA-256 conferida. `cmake/Libobs.cmake` tem o ramo Linux (`fourclip_find_libobs_linux`); num build
  de desenvolvimento o ObsRuntime acha plugins e dados no prefixo (`FOURCLIP_OBS_DEV_ROOT`).
- **Plugins no Linux:** `linux-v4l2` (câmeras), `linux-capture` (tela no X11),
  `linux-pulseaudio` (entrada de áudio; o PipeWire atende pelo mesmo protocolo), `obs-nvenc` e
  VA-API (no `obs-ffmpeg`) como H.264 de hardware, além dos comuns aos sistemas.
- **Pacote:** `tools/package-linux.sh` instala o 4clip num AppDir, copia o prefixo da libobs no
  mesmo layout em `usr/` (`lib/`, `lib/obs-modules/core/`, `share/obs/`, `bin/obs-ffmpeg-mux`)
  e roda o linuxdeploy com o linuxdeploy-plugin-qt (`QML_SOURCES_PATHS` = `qml` e `plugins`).
  A libobs acha os dados dela em `../share/obs` a partir do executável.
- **Teste de fumaça:** `tools/smoke-linux.sh` abre o AppImage (`--appimage-extract-and-run`) com
  o motor simulado (offscreen) e com a libobs num X virtual (`xvfb-run`, Mesa llvmpipe), e guarda
  as capturas (`FOURCLIP_SCREENSHOT`) como artifact.
- **Ainda não no Linux:** fonte de navegador (obs-browser/CEF), captura de tela no Wayland puro
  (PipeWire), lista de resoluções da câmera (a câmera fica na automática), MIDI, segredos no
  chaveiro do sistema, os testes com a libobs de verdade (`tst_obs*`, hoje só no macOS) e o
  `THIRD-PARTY-NOTICES.txt` montado no build (o AppImage leva os textos de
  `resources/licenses` em `usr/share/doc/fourclip`).

### Windows (x64)

- **Workflow:** job `windows` do `build.yml` (MSVC, Qt 6.12.0 do repositório oficial por
  `tools/install-qt-windows.ps1`, OpenSSL e zlib do vcpkg, sccache): um build só, com a libobs e
  os testes, `4clip-Windows-x64.zip` (`tools/package-windows.ps1`) e teste de fumaça do zip
  (`tools/smoke-windows.ps1`, motor simulado e libobs, com captura).
- **Log em UTF-8:** o `resources/4clip.manifest` (`activeCodePage` UTF-8, entra no executável
  pelo `CMakeLists.txt`) faz a libobs e o Qt gravarem acentos certos no log. O log começa com
  "4clip <versão>: sessão iniciada", e o `smoke-windows.ps1` falha se essa linha não vier em
  UTF-8. Detalhes em "Logs em UTF-8" no [BUILD.md](BUILD.md#logs-em-utf-8).
- **libobs:** binários oficiais do OBS Studio na mesma versão do macOS
  (`tools/fetch-libobs-windows.ps1`, que gera a import library `obs.lib`). `cmake/Libobs.cmake`
  tem o ramo Windows (`fourclip_find_libobs_windows`) e copia a libobs para junto do `4clip.exe` por
  `cmake/bundle-obs-windows.cmake`. Os avisos de terceiros vão ao lado do `4clip.exe`.
- **Ainda não no Windows:** fonte de navegador, lista de resoluções da câmera e os testes com a
  libobs de verdade (`tst_obs*`).

## Menu do sistema e Sobre o 4clip

Mockup: `design/mockup/About.dc.html`. `AppMenuController` (`src/controllers`, singleton QML
`AppMenu`) tem o que o Sobre mostra (versão, build, site, avisos de terceiros) e as ações do menu;
o QML só pede e abre. Ajustes e Atalhos não abrem com outro diálogo aberto (`dialogOpen`, ligado ao
`ModalState`); Sobre e Sair valem sempre, e Sair fecha a janela principal, que pergunta antes se
algo está no ar. O build é o commit curto lido ao configurar (`FOURCLIP_BUILD_ID`, só no
`AppMenuController.cpp`; `-DFOURCLIP_BUILD_ID=...` troca). Teste: `tst_appmenucontroller`.

- **macOS** (`qml/MacMenuBar.qml`): `Qt.labs.platform`, o único menu QML com papel por item.
  `AboutRole`, `PreferencesRole` (⌘,) e `QuitRole` (⌘Q) põem os itens no menu "4clip" que o sistema
  monta, com Serviços, Ocultar 4clip, Ocultar Outros e Mostrar Tudo (do próprio macOS, traduzidos
  pelo `qtbase_*.qm`). O resto fica em Ajuda. O `MenuBar` do QtQuick.Controls também vira barra
  nativa no macOS, mas sem papel: ele adivinha pelo texto em inglês, e "Sobre o 4clip" ficaria em
  Ajuda. Por isso o `menuBar` da janela fica vazio no macOS. Com `PreferencesRole` o Qt ignora o
  texto do item e pede "Preferences..." à tradução (contextos `QMenuBar` e `MAC_APPLICATION_MENU`);
  `AppMenuTranslator`, instalado pelo `LanguageController` à frente dos outros, responde "Ajustes…"
  no idioma da vez (teste em `tst_languagecontroller`).
- **Windows e Linux** (`qml/AppMenuBar.qml`): `MenuBar` do QtQuick.Controls no `menuBar` da
  janela, desenhado com o `Theme`: Arquivo (Configurações… Ctrl+,, Sair Ctrl+Q) e Ajuda (Atalhos,
  Site, Licenças, Sobre o 4clip). O `Qt.labs.platform` não tem barra nativa no Windows.
- **Sobre o 4clip** (`qml/AboutWindow.qml`): janela própria, não modal, transitória da principal.
  Abre pelo menu, pelo nome do app na barra superior e por `--open=about` (a captura sai em
  `<arquivo>-2.png`). Abrir de novo só traz a janela à frente.

## Licença

A libobs é GPL v2. Como o 4clip vai linkar a libobs, o aplicativo desktop também será GPL v2. Apps separados que só conversam pela rede (app mobile, painéis) podem ter licença própria.

> **Em revisão:** o pacote atual inclui componentes só GPL v3 (o FFmpeg do OBS e Qt HttpServer e
> Qt NetworkAuth, estes também no build sem libobs); ver "Avisos de terceiros no pacote" abaixo.
> A licença final do aplicativo depende do dono do projeto.

Terceiros que o 4clip.app leva com a fonte de navegador (`FOURCLIP_WITH_BROWSER`):

- **obs-browser** (`obs-browser.plugin`, GPL v2), binário do OBS 33.0.1. Distribuir o binário
  obriga a oferecer o código-fonte da mesma versão, que hoje não está em `external/` (o
  submódulo `plugins/obs-browser` do `obs-studio-src` está vazio).
- **Chromium Embedded Framework** (BSD-3) e o Chromium dentro dele, com centenas de licenças de
  terceiros que pedem aviso de atribuição (o "credits" do Chromium). O framework do OBS.app não
  traz esse arquivo.
- **panel.html** do Meu Hinário (MIT), já citado em `docs/plugins/MEU-HINARIO.md`.

### Avisos de terceiros no pacote

O build monta `Contents/Resources/THIRD-PARTY-NOTICES.txt` no 4clip.app (no Windows, ao lado do
`4clip.exe`, com uma seção a mais sobre o runtime do Visual C++ acrescentada por
`tools/package-windows.ps1`; `cmake/ThirdPartyNotices.cmake` chama
`cmake/make-third-party-notices.sh`). Nada é baixado:

- **Textos fixos versionados** em `resources/licenses/`, copiados dos arquivos que já estavam na
  máquina: GPL v2 (`COPYING` do obs-studio), GPL v3, LGPL v3 e LGPL v2.1 (do FFmpeg do
  Homebrew), Apache 2.0 (do OpenSSL), MPL 2.0 (do SRT), a licença BSD do Chromium (do
  Qt WebEngine), o MIT do `panel.html` e o texto da oferta do código-fonte (`source-offer.txt`).
- **O que muda com a versão**, lido no build: a licença do CEF (no `resources.pak` do framework
  do OBS.app; o framework não tem LICENSE solto), as versões do OBS e do CEF (`Info.plist`), as
  bibliotecas que o FFmpeg do OBS liga (linha de configuração gravada no `libavcodec`) e os
  licença de cada módulo do Qt e os terceiros dentro dele (pacotes `*_Attribution_*` dos SBOMs
  em `share/qt/sbom`, `cmake/qt-sbom-attributions.awk`). Os módulos vêm de
  `FOURCLIP_QT_NOTICE_MODULES` no `CMakeLists.txt`, ao lado dos `find_package` do Qt: módulo novo
  entra nessa lista. Sem o SBOM de um repositório, ou sem a linha de configuração do FFmpeg, o
  arquivo sai com um marcador `[PENDENTE: ...]` em vez de derrubar o build ou supor a licença.

Seções: oferta do código-fonte, Qt, OpenSSL, Meu Hinário (`panel.html`), libobs e as
bibliotecas que vão com ela (só com `FOURCLIP_WITH_LIBOBS`), obs-browser, Chromium Embedded
Framework e Chromium (só com `FOURCLIP_WITH_LIBOBS` e `FOURCLIP_WITH_BROWSER`) e os textos das
licenças. Mudar as opções refaz o arquivo (carimbo `third-party-notices.options` no build).
O ctest `bundle_has_third_party_notices` (`tests/check-third-party-notices.cmake`) confere o
arquivo no pacote e as seções e textos esperados para as opções do build, lidas das propriedades
`FOURCLIP_NOTICES_*` que `fourclip_add_third_party_notices` deixa no alvo `fourclip`;
`third_party_notices_script` roda o script nos casos que o build não cobre (Qt sem o SBOM de um
repositório, libobs sem navegador, FFmpeg sem configuração); `tst_thirdpartynotices`, a busca do
arquivo pelo app. O nome do arquivo só existe no CMake (`FOURCLIP_THIRD_PARTY_NOTICES_NAME`), que o
passa ao código na compilação. No Sobre e em Ajuda, "Licenças de terceiros" abre o arquivo no app
padrão do sistema (`AppMenu`, que acha o arquivo pelo `ThirdPartyNotices` de `src/app`); sem o
arquivo, o botão e o item de menu ficam desligados.

Pendências antes de distribuir (marcadas no próprio arquivo):

- Pedidos do código-fonte vão pelas issues do repositório público
  (`https://github.com/4clip/downloads/issues`), e o MIT do `panel.html` leva
  "Os autores do Meu Hinário" como titular. Trocar por um contato ou titular formal é decisão do
  dono do projeto.
- `[PENDENTE: ...]` na seção do Chromium: a lista completa de avisos do Chromium ("credits")
  não vem no OBS.app; sai do código-fonte do CEF da mesma versão.
- O código-fonte do obs-browser 33.0.1 continua fora de `external/` (submódulo vazio): a oferta
  só vale se ele for guardado junto com o da libobs e do FFmpeg do OBS.
- Licenças além da GPL v2: o FFmpeg do OBS é compilado com `--enable-gpl --enable-version3`
  (GPL v3), e Qt HttpServer e Qt NetworkAuth são GPL v3 (sem opção LGPL, conforme os SBOMs do
  Qt). Como a libobs é "GPL v2 ou posterior", o pacote com tudo isso fica sob a GPL v3 na
  prática; a frase do topo desta seção precisa ser revista pelo dono do projeto.
