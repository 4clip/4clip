# Arquitetura do Take

## Camadas

```
QML (qml/)                         apresentação, fiel a design/mockup
   │  lê propriedades e chama Q_INVOKABLE de App.<área>
AppController (src/app/)           raiz de composição (singleton `App`): cria, liga, abre projetos
   ├─ SwitcherController           preview, program, transições, T-bar, FTB
   ├─ OverlayController            overlays 1–4
   ├─ OutputController             gravação, transmissão, tela cheia no telão
   ├─ PerformanceStats             FPS, render, CPU, GPU
   └─ modelos                      InputModel (+ InputFilterModel), GroupModel, AudioModel
        │  comandos (setProgramSource, startTransition...) / sinais (progresso, stats, níveis)
Engine (src/engine/Engine.h)       interface abstrata do motor de vídeo e áudio
   ├─ SimulatedEngine              timers e placeholders, sem vídeo real
   ├─ FakeEngine (tests/)          registra comandos para os testes
   └─ ObsEngine (src/obs/)         libobs: runtime, fábrica de fontes, cenas por input,
                                   barramento de saída, displays, gravação

VideoSurface (src/display/)        janela nativa sobre um item QML onde o motor desenha;
                                   recebe App.displays e não sabe qual motor existe

core/ (src/core/)                  domínio puro usado por todos: Project, Input, InputKind, Group
```

Regras principais:

- **O QML nunca fala com o motor** e nunca decide estado. As regras ficam nos controladores, que têm testes com o `FakeEngine`.
- **O motor só executa e informa.** Trocar o simulado pela libobs não muda comportamento nem interface.
- **Projeto entra por um lugar só:** `AppController::openProject(const Project&)`. Hoje recebe `makeDemoProject()`; na etapa 4, o que o `ProjectSerializer` ler do arquivo `.take`.
- **Ids estáveis** (`InputId`) em todo lugar; o número mostrado na grade é só a posição.

## Como o modelo do vMix vira libobs (etapa 2)

| Take / vMix            | libobs                                                        |
|------------------------|---------------------------------------------------------------|
| Input                  | uma `obs_scene` com a fonte (`obs_source`) dentro             |
| Preview / Program      | duas cenas ativas; o program vai para o canal de saída 0      |
| Transição (Fade, Wipe…) | `obs_source` de transição (`fade_transition`, `wipe_transition`…) |
| T-bar                  | `obs_transition_set_manual_time`                              |
| Overlay 1–4            | canais de saída 1–4 (`obs_set_output_source`) por cima do program |
| FTB                    | transição para uma cena preta                                 |
| Gravar / Transmitir    | `obs_output` (ffmpeg_muxer / rtmp_output) + encoders          |
| Tela cheia (telão)     | janela Qt no monitor escolhido renderizando o canal de saída  |
| Preview no app         | `obs_display` desenhando dentro de um item QML (janela nativa) |

## Roteiro

1. **Interface** (feito): janela principal, motor simulado, saída em tela cheia.
2. **Motor libobs** (em andamento): feito: `ObsEngine`, cenas por input, transições reais (Fade, Wipe; Merge e Stinger ainda como fade), overlays nos canais 1–4, FTB, preview e program reais nos monitores e no telão, gravação em MP4 fragmentado, câmera padrão do sistema. Falta: miniaturas reais na grade, áudio dos inputs no mixer, FTB com fade, conferir a câmera com a permissão do macOS.
3. **Adicionar input e propriedades**: diálogos por tipo de input (telas `Add*` do mockup) e painel de propriedades.
4. **Configurações e transmissão**: YouTube/RTMP, saídas e multiview, presets (salvar e abrir).
5. **API**: WebSocket (porta 4600), HTTP (4601), webhooks, pareamento do app mobile.
6. **Igreja**: fontes de Hinário (Meu Hinário) e Bíblia.

## Licença

A libobs é GPL v2. Como o Take vai linkar a libobs, o aplicativo desktop também será GPL v2. Apps separados que só conversam pela rede (app mobile, painéis) podem ter licença própria.
