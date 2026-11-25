# 4clip Remoto — briefing da primeira etapa

App de celular (iOS e Android) que controla o **4clip** — switcher de vídeo ao vivo para igrejas,
no estilo do vMix — pela rede local. É usado **durante o evento ao vivo** por voluntários:
confiabilidade e clareza valem mais que enfeite.

Este arquivo é o contrato da primeira etapa. Quem revisa vai conferir item por item.

## Stack (decidida, não troque)

- **Expo** (SDK estável mais recente) + **React Native** + **TypeScript** em modo `strict`.
- Navegação com **expo-router**, quatro abas: Inputs, Áudio, Hinário, Conexão.
- Estado global com **zustand** (pequeno, sem boilerplate).
- Bibliotecas: `expo-camera` (QR), `expo-keep-awake`, `expo-haptics`, `expo-secure-store` (tokens),
  `expo-device` (nome do aparelho), `react-native-zeroconf` (mDNS), `react-native-reanimated` +
  `react-native-gesture-handler` (faders), `expo-linking` (esquema `fourclip://`).
- Testes com **jest** (`jest-expo`). Lint com eslint (config do Expo) e `tsc --noEmit`.
- O app roda com **dev client** (`expo-dev-client`), não no Expo Go (o mDNS é nativo).

## Onde fica

Tudo dentro de `mobile/` deste repositório. **Não mexa em nada fora de `mobile/`** (o 4clip em
C++/Qt é de outra sessão). `node_modules` fora do git (`.gitignore` em `mobile/`).

## Proibido nesta máquina

A máquina trava com builds nativos paralelos. **Nunca rode**: `expo run:ios`, `expo run:android`,
`expo prebuild`, `pod install`, `xcodebuild`, `gradlew`, `eas build`, simulador/emulador, nem
cmake/ctest do 4clip. Permitido: `npm install`, `npx create-expo-app`, `npx expo install`,
`npx tsc --noEmit`, `npx jest`, `npx eslint`, `npx expo-doctor`.

## Leia antes

- `docs/API.md` — o protocolo inteiro (WebSocket 4600, `hello`, `pair`, `function`, `state`,
  eventos, códigos de fechamento, permissões, funções e parâmetros). É a fonte da verdade.
- `design/mockup/MobileConnect.dc.html`, `MobileInputs.dc.html`, `MobileAudio.dc.html`,
  `MobileHymnal.dc.html` — as quatro telas (HTML com a lógica de exemplo no `<script>` do fim).
- `design/STYLE.md` — cores, tipografia (Inter e JetBrains Mono), raios, contraste.

## Arquitetura (camadas, como no 4clip)

```
app/ (telas expo-router)  ──►  src/store (zustand)  ──►  src/api/FourclipClient  ──►  WebSocket
                                       │
src/theme, src/i18n, src/components ◄──┘           src/discovery, src/pairing, src/storage
```

- `src/api/` é **TypeScript puro, sem React**: `FourclipClient` (conexão, `hello`, `pair`, `call(name,
  params)` devolvendo Promise casada pelo `id`, `requestState()`, eventos tipados, ping de
  latência, reconexão), `protocol.ts` (tipos de todas as mensagens da API), `reducer.ts` (aplica
  `state` e cada evento num `FourclipState` imutável). Recebe a fábrica de WebSocket pelo construtor
  (para os testes usarem um falso).
- `src/store/` liga o `FourclipClient` ao React. Telas **só leem o store e chamam ações**; nenhuma
  tela monta JSON da API nem abre socket.
- `src/discovery/`: interface `Discovery` com implementação mDNS (`react-native-zeroconf`,
  serviço `_fourclip._tcp`) e uma implementação vazia quando o módulo nativo não existe (testes, Expo
  Go). O 4clip **ainda não se anuncia** na rede: a lista pode vir vazia, a tela tem que lidar bem.
- `src/pairing/`: leitura e validação do link do QR (ver abaixo), sem React, com testes.
- `src/storage/`: tokens no `expo-secure-store`, chave por `host:porta`; lista de 4clips
  conhecidos (nome, host, porta, último uso).
- `src/theme/`: tokens do `STYLE.md` (cores, fontes, raios, espaçamentos). Nenhuma cor solta nas
  telas.
- `src/i18n/pt-BR.ts`: **todos** os textos visíveis num só lugar (preparado para outros idiomas
  depois). Telas não têm string literal visível.
- Arquivos pequenos: componente ou função grande demais vira outro arquivo. Componentes
  reutilizáveis (`TButton`, `Fader`, `TallyBadge`, `PreviewFrame`, `TabBar`...) em
  `src/components/`.

## Comportamento da conexão (o mais importante, com testes)

- Conectar: abre `ws://host:porta` e manda o `hello` **na hora** (o 4clip fecha em 5 s), com
  `client` = nome do aparelho (`expo-device`).
- Depois do `hello` ok: guarda `permissions`, pede `state`, aplica eventos.
- **Pareamento**: sem token, manda `{"type":"pair","id":...,"code":"482913","client":...}`; no
  `paired`, guarda o token no secure-store e manda o `hello` na mesma conexão. Mostra mensagens
  claras para `invalid_code`, `code_expired`, `too_many_attempts`, `pairing_failed`.
- **Reconexão automática** com espera crescente (0,5 s → 1 → 2 → 5 s, máximo 5 s) para queda de
  rede e `1001` (servidor desligado). Ao reconectar, pede o `state` de novo (nunca confia no estado
  velho). Mostra "Reconectando…" sem apagar a tela.
- Códigos de fechamento: `4000` (operador desconectou) → **não** reconecta, avisa. `4001`
  (token inválido/revogado/trocado) → apaga o token salvo daquele 4clip e volta para Conexão.
  `4003` (limite de clientes) → avisa e tenta de novo devagar. `1009` → bug do app, loga.
- **Latência**: `{"type":"ping","id":n}` a cada 5 s, mede até o `pong`, mostra "12 ms" no topo.
  Sem `pong` em 10 s → considera a conexão caída e reconecta.
- App em segundo plano: fecha a conexão; ao voltar, reconecta e pede o `state`.
- **Tela sempre ligada** (`expo-keep-awake`) enquanto conectado.
- **Permissões**: controle sem permissão fica desabilitado com o motivo (ex.: sem `broadcast`,
  gravação e transmissão não aparecem como botões; no mockup de Conexão há a lista "O que este
  celular pode fazer"). `result` com `forbidden` mostra aviso curto.
- Funções mandam o input como `"id:N"` (nunca a posição, que muda ao reordenar).
- Erros de `result` (`ok:false`) aparecem num aviso curto e somem sozinhos; "Aguarde: uma
  transição está em andamento" não é erro grave.
- Retorno tátil (`expo-haptics`) no Cut, Fade, Quick Play e FTB.

## Link do QR (combinado com o 4clip)

```
fourclip://pair?host=192.168.0.10&port=4600&code=482913&name=MacBook%20da%20m%C3%ADdia
```

- `host` e `code` obrigatórios; `port` padrão 4600; `name` opcional (nome do computador).
- Validar: host IPv4/IPv6/nome simples, porta 1–65535, código 6 dígitos (espaços ignorados).
  Link inválido → mensagem clara, nunca conecta a nada.
- O app registra o esquema `fourclip` (`app.json`): a câmera do sistema abre o app direto no
  pareamento. O leitor dentro do app (`expo-camera`) usa o mesmo parser.
- O 4clip ainda não mostra o QR (vai ser ligado pela outra sessão); o código digitado já funciona.

## Telas (fiéis aos mockups)

Siga layout, hierarquia, cores e textos dos mockups. **Troque "culto" por "evento"** em todo texto
(ex.: "Culto de domingo" → "Evento de domingo", "FILA DO CULTO" → "FILA DO EVENTO"). "Igreja" pode;
**nunca** "templo". O nome do projeto e do computador vêm da API quando existirem; enquanto não
vierem, mostre o nome do 4clip (do QR/mDNS ou o IP), não um texto inventado.

1. **Conexão** (`MobileConnect`): estado conectado (4clip atual, IP:porta, latência, permissões,
   Desconectar, Ir para os inputs) e desconectado com as quatro formas: **Na rede** (lista do
   mDNS + 4clips já usados), **QR code**, **Código** (6 dígitos + endereço) e **Manual** (IP,
   porta, token). Os textos do mockup que dizem "Conectar celular" no computador: use "Parear app
   mobile › Gerar código", que é o nome real no 4clip.
2. **Inputs** (`MobileInputs`): topo com nome, latência e "AO VIVO" + tempo quando transmitindo
   (só se o `state` disser que transmite). Quadros PREVIEW e PROGRAM, overlays OV1–OV4, faixa
   de FTB, botões Quick Play / CUT / FADE (duração da transição padrão vinda de `transitions`),
   filtros por tipo, grade de inputs com tally (program/preview/off) — tocar manda ao preview,
   "Cut" do item manda direto. Overlays e FTB como no mockup.
3. **Áudio** (`MobileAudio`): canais do mixer do `state.audio` com fader vertical (0–100, mostra
   `volumeDb`), mudo, Master; trava contra toque acidental (o "lockLabel" do mockup). Fader manda
   `SetVolume` com limite de frequência (no máximo ~15 por segundo e sempre o valor final ao
   soltar), e não pula de volta enquanto o dedo está nele quando chega o evento `audio`.
4. **Hinário** (`MobileHymnal`): mostra o que chega pelo evento de plugin `hymn.changed`
   (hinário, número, título, estrofe x/y, texto, `presentation`). As ações que a API ainda não
   tem (pular estrofe, ocultar letra, fila, buscar hino) ficam **desabilitadas** com um comentário
   `// Aguarda API do Meu Hinário` — nunca um botão que não faz nada. Sem evento recebido: estado
   vazio explicando que o plugin Meu Hinário precisa estar ativo no 4clip.

**Prévias de vídeo**: a API ainda não tem imagens. `PreviewFrame` mostra bloco colorido com ícone
do `kind` e o nome do input (como o mockup faz). Deixe uma interface `SnapshotSource` com a
implementação vazia; ela vai buscar `GET http://host:4601/api/v1/snapshot?...` quando o 4clip
tiver isso. Não chame endpoint que não existe.

Visual: tema escuro do `STYLE.md`, Inter e JetBrains Mono (`expo-font` / `@expo-google-fonts`),
alvos de toque ≥ 44 pt, `accessibilityLabel` em todo botão só com ícone, contraste ≥ 4.5:1,
ícones SVG de traço (`react-native-svg`) — nunca emoji.

## Testes obrigatórios (jest, sem rede real)

- `FourclipClient` com WebSocket falso: hello ok/erro; pair ok e cada erro; casamento de `id` em
  `call`; eventos chegando antes do `result`; reconexão com espera crescente; cada código de
  fechamento (4000 não reconecta, 4001 apaga token, 1001 reconecta); ping/pong e timeout; pedir
  `state` depois de reconectar.
- `reducer`: `state` completo e cada evento da tabela da API (`program`, `preview`, `overlays`,
  `ftb`, `recording`, `streaming`, `multiCorder`, `replay`, `inputs`, `audio`, `transitions`,
  `hymn.changed`).
- Parser do link do QR: válidos e inválidos.
- Limitador do fader (frequência e valor final).

## Entrega

- `mobile/README.md`: o que é, como rodar (`npm install`, dev client pelo **EAS na nuvem** —
  descreva os passos, não rode —, `npx expo start --dev-client`), estrutura de pastas, como testar.
- `mobile/docs/PEDIDOS-AO-4CLIP.md`: o que o 4clip precisa expor e ainda não expõe (QR do
  pareamento, anúncio mDNS `_fourclip._tcp` com TXT `name`, `protocol`, nome do projeto e do
  computador no `hello`/`state`, snapshot JPEG, funções do hinário), com o formato esperado.
- `npx tsc --noEmit`, `npx eslint .` e `npx jest` passando.
- **Commits** pequenos e frequentes no branch atual, mensagens em **português no imperativo**
  ("Adiciona cliente WebSocket do 4clip"), **sem** `Co-authored-by` nem qualquer menção a IA.
  Não faça push nem merge.
- No fim, uma resposta com: o que foi feito, o que ficou de fora e por quê, e os comandos de
  verificação com o resultado.
