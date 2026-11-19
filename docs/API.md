# API do Take

O Take pode ser controlado pela rede local: app de celular, Stream Deck, Bitfocus Companion,
planilhas, scripts e outros programas da igreja. São dois jeitos de falar com ele:

| | WebSocket | HTTP |
|---|---|---|
| Porta padrão | 4600 | 4601 |
| Para quê | controle em tempo real e eventos (tally, o que está no ar) | comandos simples por URL, no estilo da API do vMix |
| Endereço | `ws://IP-do-computador:4600` | `http://IP-do-computador:4601/api/v1` |

Os dois usam os mesmos **tokens de acesso** (com [permissões](#permissões-por-token)) e executam
as mesmas [funções](#funções).

Apps feitos para o OBS também conectam, pelo protocolo deles: veja [obs-websocket v5](#obs-websocket-v5).

## Como ligar

1. No Take, abra **Configurações › API e WebSocket**.
2. Ligue o **Servidor WebSocket** e/ou a **API HTTP**. As portas podem ser trocadas (1024 a 65535).
3. Copie o **endereço** e o **token de acesso**. O aparelho precisa estar na mesma rede que o
   computador do Take.

Se a porta já estiver em uso por outro programa, o status mostra "Porta 4600 em uso": troque a
porta ou feche o outro programa. As configurações valem para o computador, não para o preset.

## Token de acesso

- Gerado na primeira vez que um servidor é ligado (`stk_` + 43 caracteres). Antes disso, Mostrar
  e Copiar ficam desligados. Fica no cofre do sistema (Keychain no macOS), nunca no arquivo do
  preset.
- Se o cofre não deixar ler o token (acesso negado ao Keychain), os servidores ficam parados com
  o status "Sem acesso ao token no cofre do sistema", e o token salvo **não** é trocado: libere o
  acesso e ligue o servidor de novo, ou use **Gerar novo** (aí os aparelhos precisam do novo).
- **Quem tem o token controla tudo.** Não compartilhe em grupos.
- **Gerar novo** troca o token na hora: os clientes conectados pelo WebSocket **com o token
  principal** são desconectados (código 4001) e precisam do token novo. Quem usa um token extra
  continua conectado.

## Permissões por token

O token principal pode tudo. Para cada aparelho ou programa dá para criar um **token extra** só
com o que ele precisa (Configurações › API e WebSocket › Permissões por token › **+ Novo token**).
O token extra aparece inteiro **uma única vez**, ao ser criado: copie e cole no aparelho. Depois
ele só aparece mascarado; se perder, revogue e crie outro.

| Permissão (`permissions`) | Coluna na tela | Libera |
|---|---|---|
| `read` | Leitura | `state` (WebSocket e HTTP) e os eventos |
| `inputs` | Inputs | preview, program, transições, overlays, Fade to Black, `NextItem`/`PreviousItem` |
| `broadcast` | Transmissão | gravar, transmitir, MultiCorder e replay |
| `audio` | Áudio | volume, mudo e envio aos buses dos canais do mixer, Master e liga/desliga dos buses; também pelo [obs-websocket](#obs-websocket-v5) (`SetInputMute`, `ToggleInputMute`, `SetInputVolume`) |

- Um token novo começa só com Leitura; marque o resto na tabela. Mudar uma permissão vale na hora,
  inclusive para quem já está conectado.
- Sem a permissão, nada é executado e a resposta é `forbidden` (WebSocket: `{"type":"result",
  "ok":false,"code":"forbidden"}` numa função, `{"type":"error","code":"forbidden"}` no `state`;
  HTTP: 403). A conexão continua.
- Sem `read`, a conexão não recebe eventos.
- **Revogar** apaga o token: quem estava conectado com ele cai na hora (código 4001) e ele não
  entra mais.
- Renomear muda o nome mostrado em "Conectados agora".
- Os tokens extras valem para o computador (como o principal): o segredo de cada um fica no
  cofre do sistema e o nome e as permissões nas configurações do app, nunca no preset.
- O Take confere o token recebido contra todos os tokens, sempre todos e em tempo constante: o
  tempo de resposta não diz se um token existe.

## Parear o app mobile

O app Take Remoto ganha um token próprio sem ninguém digitar o token:

1. No Take, **Parear app mobile › Gerar código**. Aparece um código de 6 dígitos (ex.: `482 913`),
   o endereço do WebSocket e a contagem regressiva. O servidor WebSocket precisa estar ligado.
2. O app conecta ao WebSocket e, **sem token**, manda o código como primeira mensagem:

```json
{"type": "pair", "id": "p1", "code": "482913", "client": "iPhone da Ana"}
```

3. Resposta:

```json
{"type": "paired", "id": "p1", "token": "stk_...", "permissions": ["read", "inputs", "audio"]}
```

4. O app guarda o token e manda o `hello` normal (na mesma conexão ou numa nova).

- O código vale por **5 minutos** e **uma vez só**; "Gerar outro código" invalida o anterior.
- O token criado leva o nome do `client` (sem nome: "App mobile") e as permissões do modelo
  "App mobile", fixo: Leitura, Inputs e Áudio (tudo menos Transmissão). Não há um token "App
  mobile" que mude esse modelo; o token novo aparece na tabela de permissões, onde dá para mudar
  as permissões dele depois de pareado.
- Espaços no código são ignorados (`"482 913"` vale).
- Código errado ou vencido responde um erro e conta como tentativa. Com **5 tentativas erradas no
  último minuto** (somando todas as conexões), o pareamento recusa tudo, até o código certo, até
  a janela passar ou o operador gerar outro código (o código novo zera a janela). Sem código
  gerado a tentativa responde `invalid_code` mas não conta na janela. Uma conexão que erra
  **3 vezes** é fechada (4001).
- Pela API HTTP não há pareamento.
- O QR code chega com o app Take Remoto; por enquanto, digite o código.

| `code` do erro | Quando |
|---|---|
| `invalid_code` | nenhum código gerado, ou outro código |
| `code_expired` | o código certo, depois dos 5 minutos |
| `too_many_attempts` | 5 tentativas erradas no último minuto |
| `pairing_failed` | o Take não conseguiu guardar o token no cofre do sistema |

## WebSocket

Mensagens de texto em JSON. Toda mensagem tem `type`. Pedidos podem ter `id` (texto ou número),
que volta igual na resposta: use para casar pedido e resposta.

### 1. Apresentação (`hello`)

A primeira mensagem tem que ser um `hello` com um token válido (o principal ou um extra), em até
5 segundos (ou um [`pair`](#parear-o-app-mobile)):

```json
{"type": "hello", "token": "stk_...", "client": "Stream Deck XL"}
```

`client` é o nome que aparece em "Conectados agora". Resposta:

```json
{"type": "hello", "ok": true, "server": "Take", "protocol": 1, "permissions": ["read", "inputs", "broadcast", "audio"]}
```

`permissions`: o que este token pode no momento do `hello` (pode mudar depois, na tela).

Sem `hello` a tempo, `hello` sem token, token errado ou qualquer outra mensagem antes do `hello`
(exceto `pair`): o Take fecha a conexão com o código **4001** e o motivo.

### 2. Executar uma função

```json
{"type": "function", "id": "7", "name": "Cut", "params": {"input": 2}}
```

```json
{"type": "result", "id": "7", "ok": true}
{"type": "result", "id": "8", "ok": false, "error": "Input não encontrado: 99"}
{"type": "result", "id": "9", "ok": false, "code": "forbidden", "error": "Este token não tem permissão para Cut."}
```

Eventos causados pela função (ex.: `program`) podem chegar antes do `result`.

### 3. Pedir o estado

```json
{"type": "state", "id": "8"}
```

```json
{
  "type": "state", "id": "8",
  "state": {
    "program":  {"id": 1, "number": 1, "name": "Câmera Púlpito"},
    "preview":  {"id": 4, "number": 4, "name": "Boas-vindas"},
    "overlays": [null, {"id": 9, "number": 9, "name": "Logo da igreja"}, null, null],
    "ftb": false,
    "recording": true,
    "streaming": false,
    "multiCorder": false,
    "replay": true,
    "inputs": [
      {"id": 1, "number": 1, "name": "Câmera Púlpito", "kind": "camera", "state": "program"},
      {"id": 2, "number": 2, "name": "Câmera Geral", "kind": "camera", "state": "off"},
      {"id": 6, "number": 3, "name": "Congregação Centro", "kind": "stream", "state": "off", "signal": "live"}
    ],
    "audio": {
      "channels": [
        {"number": 1, "name": "Master", "master": true, "volume": 62, "volumeDb": -4.2, "muted": false, "buses": []},
        {"number": 2, "name": "Mic Púlpito", "master": false, "volume": 50, "volumeDb": -6, "muted": false, "buses": ["M", "A"]}
      ],
      "buses": [
        {"bus": "A", "name": "Retorno do palco", "active": true},
        {"bus": "B", "name": "", "active": false}
      ]
    },
    "transitions": [
      {"number": 1, "name": "Fade", "kind": "Fade", "durationMs": 500},
      {"number": 2, "name": "Stinger 1", "kind": "Stinger", "durationMs": 1200},
      {"number": 3, "name": "Wipe", "kind": "Wipe", "durationMs": 800},
      {"number": 4, "name": "Stinger 2", "kind": "Stinger", "durationMs": 1200}
    ]
  }
}
```

- `program`, `preview` e cada item de `overlays`: o input ou `null`.
- `inputs`: na ordem da grade. `id` é estável (não muda ao reordenar); `number` é a posição na
  grade (1 = primeiro). `kind`: `camera`, `screen`, `network` (NDI), `stream` (SRT, RTMP, HLS...),
  `video`, `image`, `list`, `slides`, `title`, `browser`, `plugin`.
- `signal`: só nos inputs `stream`, o sinal medido agora: `connecting` (ainda não chegou nada;
  no SRT listener, esperando quem envia), `live` (recebendo) ou `lost` (chegava e parou; o Take
  tenta reconectar se o input pede). Ao mudar, sai o evento `inputs`.
- `state` de cada input é o tally: `program` (no ar, inclusive como overlay), `preview` ou `off`.
- `audio`: os canais do mixer na ordem da tela (`number` 1 = a primeira faixa da esquerda) e os
  cinco buses A–E (`name` vazio: o operador não deu nome; a tela mostra "Bus A"). `volume` é a
  escala do vMix (0–100; 100 = 0 dB; acima de 0 dB continua 100) e `volumeDb` o valor exato do
  fader. `buses` do canal são as marcas de envio (`M` = Master): um bus desligado pode estar
  marcado e só vale quando for ativado. O Master não tem envio. Os medidores não aparecem.
- `multiCorder`: o MultiCorder (um arquivo por input) está gravando. `replay`: o replay está
  guardando os últimos segundos do program (dá para usar `SaveReplay`).
- `transitions`: os 4 botões de transição do painel (Configurações › Transições), na ordem.
  `number` 1 é a transição padrão (a do Quick Play). `name` é o que `Transition` e os atalhos
  aceitam: o nome do tipo, numerado quando dois botões têm o mesmo tipo. `kind`: `Cut`, `Fade`,
  `Merge`, `Wipe` ou `Stinger`. `durationMs` é 0 no Cut; no Stinger é a configurada (a duração
  real vem do vídeo; sem o vídeo, o Stinger roda como Fade com essa duração).

### 4. Eventos

Depois do `hello`, o Take empurra eventos sempre que algo muda de fato (só para tokens com a
permissão `read`):

```json
{"type": "event", "event": "program", "data": {"input": {"id": 4, "number": 4, "name": "Boas-vindas"}}}
```

| `event` | `data` |
|---|---|
| `program` | `{"input": {...} \| null}` |
| `preview` | `{"input": {...} \| null}` |
| `overlays` | `{"overlays": [4 itens: {...} \| null]}` |
| `ftb` | `{"active": true \| false}` (Fade to Black) |
| `recording` | `{"active": true \| false}` |
| `streaming` | `{"active": true \| false}` |
| `multiCorder` | `{"active": true \| false}` |
| `replay` | `{"active": true \| false}`: o replay começou ou parou de guardar os últimos segundos |
| `inputs` | `{"inputs": [{"id", "number", "name", "kind", "signal"?}]}`: a lista mudou (input novo, removido, renomeado, reordenado) ou o `signal` de um input `stream` mudou |
| `audio` | o mesmo `audio` do `state`: mudou volume, mudo, nome ou envio de um canal, ou um bus foi ligado, desligado ou renomeado (nunca pelos medidores) |
| `transitions` | `{"transitions": [...]}`, o mesmo do `state`: um botão de transição mudou de tipo ou de duração |

Gravar, transmitir, o MultiCorder e o replay mudam quando o motor confirma, não no instante do
pedido.

**Eventos de plugins.** Um plugin ativo pode publicar eventos (ex.: o Meu Hinário publica
`hymn.changed`). Eles chegam com o **nome declarado pelo plugin**, sempre com ponto, então nunca
se confundem com os acima, e com o mesmo `data` do webhook (ver
[WEBHOOKS.md](WEBHOOKS.md#eventos)). Não entram no `state`. Plugin desativado não publica.
No `hymn.changed`, `presentation` diz de qual apresentação veio (`main` ou outra, quando o
telão e um retorno mostram hinos diferentes).

```json
{"type": "event", "event": "hymn.changed", "data": {"presentation": "main", "hymnal": "Harpa Cristã", "number": 15, "title": "…", "stanza": 2, "stanzas": 4, "chorus": false, "text": "…"}}
```

### 5. Outras mensagens

- `{"type": "ping", "id": 1}` → `{"type": "pong", "id": 1}`.
- Erros não derrubam a conexão:

```json
{"type": "error", "code": "invalid_json", "error": "Mensagem não é um objeto JSON válido."}
{"type": "error", "id": "x", "code": "unknown_type", "error": "Tipo de mensagem desconhecido: voar"}
```

| `code` | Quando |
|---|---|
| `invalid_json` | a mensagem não é um objeto JSON |
| `unknown_type` | `type` desconhecido |
| `invalid_params` | `params` não é um objeto, ou tem valor que não é texto, número ou booleano (ex.: `"input": {"id": 3}`; mande `"input": "id:3"`) |
| `binary_not_supported` | mensagem binária (use texto) |
| `forbidden` | `state` sem a permissão `read` (funções sem permissão respondem `result` com este `code`) |
| `invalid_code`, `code_expired`, `too_many_attempts`, `pairing_failed` | [pareamento](#parear-o-app-mobile) |

### Limites e fechamento

- Até **32** clientes autenticados ao mesmo tempo. Conexões que ainda não mandaram o `hello`
  não ocupam essas vagas: no máximo 8 esperam o `hello`, e a mais antiga sai (4001) quando chega
  outra. Mande o `hello` logo ao conectar.
- Antes do `hello`, mensagens de até **4 KB**; depois, até **64 KB**. Maiores fecham a conexão
  com o código 1009, já pelo cabeçalho do frame.
- O Take manda um ping do WebSocket a cada 15 s. Quem não responder até o ping seguinte é
  desconectado (bibliotecas WebSocket respondem sozinhas). Assim um aparelho que saiu da rede
  sem fechar não fica na lista.
- Depois que o Take fecha a conexão (Desconectar, token trocado, servidor desligado), nada mais
  que chegar por ela é executado, e ela para de receber eventos na hora.
- Sem TLS (`ws://`): use só na rede local da igreja.

| Código de fechamento | Motivo |
|---|---|
| 4000 | desconectado pelo operador (botão "Desconectar") |
| 4001 | sem `hello` em 5 s, token ausente ou errado, token principal trocado, token revogado, 3 códigos de pareamento errados |
| 4003 | limite de clientes atingido |
| 1001 | servidor desligado |
| 1009 | mensagem maior que o limite (4 KB antes do `hello`, 64 KB depois) |

### Exemplo (JavaScript)

```js
const ws = new WebSocket("ws://192.168.0.10:4600");
ws.onopen = () => ws.send(JSON.stringify({type: "hello", token: "stk_...", client: "Meu painel"}));
ws.onmessage = (e) => {
  const msg = JSON.parse(e.data);
  if (msg.type === "hello") ws.send(JSON.stringify({type: "function", id: "1", name: "QuickPlay", params: {input: 3}}));
  if (msg.type === "event" && msg.event === "program") console.log("No ar:", msg.data.input?.name);
};
```

## HTTP

Base: `http://IP-do-computador:4601/api/v1`. Aceita `GET` e `POST` (no POST, os mesmos
parâmetros podem ir no corpo como formulário `application/x-www-form-urlencoded`).

### Token

Pelo cabeçalho (preferível; `Bearer` sem diferenciar maiúsculas) ou pela URL, para programas
que só sabem abrir um endereço:

```
Authorization: Bearer stk_...
http://192.168.0.10:4601/api/v1/function?name=Cut&token=stk_...
```

### Executar uma função

```
GET /api/v1/function?name=<função>&<parâmetros>
```

```bash
curl -H "Authorization: Bearer stk_..." "http://192.168.0.10:4601/api/v1/function?name=Cut&input=2"
curl "http://192.168.0.10:4601/api/v1/function?name=OverlayInput1In&input=Logo%20da%20igreja&token=stk_..."
curl -X POST -H "Authorization: Bearer stk_..." -d "name=PreviewInput&input=3" "http://192.168.0.10:4601/api/v1/function"
```

Os nomes dos parâmetros não diferenciam maiúsculas (`Input=2` ou `input=2`). Espaços na URL como
`%20` ou `+`.

### Ler o estado

```bash
curl -H "Authorization: Bearer stk_..." "http://192.168.0.10:4601/api/v1/state"
```

Responde o mesmo objeto `state` do WebSocket (sem o envelope `type`).

### Respostas

| Status | Corpo | Quando |
|---|---|---|
| 200 | `{"ok": true}` (ou o estado) | deu certo |
| 400 | `{"ok": false, "error": "..."}` | a função falhou (nome, input ou parâmetro inválido, transição em andamento...) |
| 401 | `{"ok": false, "error": "Token de acesso ausente ou inválido."}` | sem token ou token errado |
| 403 | `{"ok": false, "code": "forbidden", "error": "..."}` | o token não tem a permissão da função (ou `read`, no `state`) |
| 404 | `{"ok": false, "error": "Endereço não encontrado."}` | caminho desconhecido |
| 405 | `{"ok": false, "error": "Use GET ou POST."}` | outro método (PUT, DELETE...) |

O corpo do POST pode ter até **64 KB**. Acima disso a conexão é fechada sem resposta (limite do
servidor HTTP usado); mande os parâmetros na URL ou num corpo menor.

Sem cabeçalhos CORS: páginas da web de outros endereços não conseguem chamar a API pelo navegador.

## Funções

Nomes como no vMix, sem diferenciar maiúsculas (`Cut`, `cut`, `CUT`). A coluna "Permissão" diz o
que o token precisa ter.

### O parâmetro `input`

| Valor | Significa |
|---|---|
| `2` | posição na grade (1 = primeiro) |
| `Câmera Geral` | nome exato do input (maiúsculas e acentos contam) |
| `id:12` | o `id` estável do input (o mesmo do `state`), que não muda ao reordenar |

Um número é sempre a posição. Input que não existe: a função falha com "Input não encontrado".
`input` vazio (`input=`) também falha: nunca vira "sem input", para não agir no preview ou no
program por engano.

### Lista

| Função | Parâmetros | Permissão | O que faz |
|---|---|---|---|
| `Cut` | `input` (opcional) | `inputs` | Corte seco do preview para o program. Com `input`, ele vai ao preview antes. |
| `Fade` | `input` (opcional), `duration` (ms, opcional) | `inputs` | Leva o preview ao ar com um Fade, como no vMix: nunca o Stinger de um botão nem a transição própria do input. Sem `duration`, 500 ms (ajustada a 100–10000 ms). |
| `QuickPlay` | `input` (opcional) | `inputs` | Leva o preview ao ar com a transição padrão. Com `input`, ele vai ao preview antes. |
| `Transition` | `transition` (nome do botão), `input` (opcional) | `inputs` | Leva o preview ao ar com o botão de transição desse nome, sem diferenciar maiúsculas: `Fade`, `Wipe`, `Stinger 2`... (o `name` do `state`). Só o tipo (`Stinger`) vale o primeiro botão desse tipo. |
| `Transition1` … `Transition4` | `input` (opcional) | `inputs` | Leva o preview ao ar com o 1º … 4º botão de transição. |
| `Stinger1` … `Stinger4` | `input` (opcional) | `inputs` | Leva o preview ao ar com o 1º … 4º botão do tipo Stinger (falha se não houver). |
| `SetTransitionEffect1` … `SetTransitionEffect4` | `value` (`Cut`, `Fade`, `Merge`, `Wipe`, `Stinger`) | `inputs` | Troca o tipo do botão. Os outros efeitos do vMix (Zoom, Fly...) falham. |
| `SetTransitionDuration1` … `SetTransitionDuration4` | `value` (ms) | `inputs` | Troca a duração do botão, ajustada a 100–10000 ms. Num botão Cut, falha. |
| `PreviewInput` | `input` | `inputs` | Põe o input no preview. |
| `CutDirect` | `input` | `inputs` | Põe o input direto no program, sem mexer no preview. |
| `OverlayInput1` … `OverlayInput4` | `input` (opcional; padrão: o do preview) | `inputs` | Liga o input no overlay; se ele já está lá, desliga. |
| `OverlayInput1In` … `OverlayInput4In` | `input` (opcional; padrão: o do preview) | `inputs` | Liga o input no overlay (se já está, nada muda). |
| `OverlayInput1Out` … `OverlayInput4Out` | | `inputs` | Desliga o overlay. |
| `OverlayInputAllOff` | | `inputs` | Desliga os quatro overlays. |
| `FadeToBlack` | | `inputs` | Liga/desliga o Fade to Black. |
| `StartRecording` | | `broadcast` | Começa a gravar (se já grava, nada muda). Falha se a gravação não está configurada. |
| `StopRecording` | | `broadcast` | Para a gravação, **sem pedir confirmação** ao operador. |
| `StartStreaming` | | `broadcast` | Começa a transmitir. Falha se nenhum destino está pronto (ex.: sem chave). |
| `StopStreaming` | | `broadcast` | Para a transmissão, **sem pedir confirmação** ao operador. |
| `StartMultiCorder` | | `broadcast` | Começa o MultiCorder: cada input marcado em Configurações › Gravação num arquivo próprio (se já grava, nada muda). Falha sem inputs marcados ou sem pasta. |
| `StopMultiCorder` | | `broadcast` | Para o MultiCorder, **sem pedir confirmação** ao operador. A gravação do program continua. |
| `SaveReplay` | | `broadcast` | Grava os últimos segundos guardados pelo replay na pasta das gravações (como a tecla F9). Falha com o replay desligado ou com o replay anterior ainda sendo salvo. |
| `NextItem` | `input` (opcional; padrão: o do program) | `inputs` | Próximo item da Lista ou próxima página dos Slides. |
| `PreviousItem` | `input` (opcional; padrão: o do program) | `inputs` | Item ou página anterior. |

### Áudio

O `input` das funções de áudio é um **canal do mixer** (não um input da grade): o nome do canal
(sem diferenciar maiúsculas) ou o número da faixa, da esquerda para a direita, começando em 1
(contando o Master). O som dos inputs (vídeo, câmera) vai sempre ao Master e não tem fader na
API. Todas exigem a permissão `audio`.

| Função | Parâmetros | O que faz |
|---|---|---|
| `SetVolume` | `input`, `value` (0–100) | Volume do canal na escala do vMix: 100 = 0 dB (nível original), 50 ≈ -6 dB, 0 = mínimo do fader (-60 dB, **não** é silêncio; para calar use `AudioOff`). |
| `Audio` | `input` | Liga/desliga o som do canal (mudo). |
| `AudioOn` / `AudioOff` | `input` | Tira o mudo / põe no mudo (se já está, nada muda). |
| `AudioBus` | `input`, `value` (`M` ou `A`–`E`) | Envia o canal ao Master ou ao bus; se já envia, tira. |
| `AudioBusOn` / `AudioBusOff` | `input`, `value` (`M` ou `A`–`E`) | Envia / tira (se já está assim, nada muda). Enviar a um bus desligado falha. |
| `SetMasterVolume` | `value` (0–100) | Volume da faixa Master: vale para todos os canais do mixer. O som dos inputs da grade (vídeo, câmera) **não** muda. |
| `MasterAudio` | | Liga/desliga o som da faixa Master: mudo de todos os canais do mixer. O som dos inputs da grade continua indo para a transmissão e a gravação. |
| `MasterAudioOn` / `MasterAudioOff` | | Tira o mudo / põe no mudo da faixa Master (só os canais do mixer, como acima). |
| `BusAAudio` … `BusEAudio` | | Liga/desliga o bus (Configurações › Áudio › Ativo). |
| `BusAAudioOn` … `BusEAudioOff` | | Liga / desliga o bus (se já está, nada muda). |

- Os buses são A–E: a libobs mistura até 6 saídas, o Master e 5 buses (o vMix tem A–G).
- Não há volume por bus (`SetBusAVolume` do vMix) nem fade de volume (`SetVolumeFade`): a libobs
  não tem volume por mixagem; o nível de um canal num bus é o do fader dele. O volume e o mudo
  do Master também valem nos buses.
- A transmissão e a gravação usam sempre o Master. Um bus toca na saída física escolhida em
  Configurações › Áudio ou nos fones.

`StartMultiCorder` e `StopMultiCorder` têm os nomes das funções do vMix. O vMix não tem um
"salvar replay" de um passo só (lá se marca entrada e saída e se exporta), então `SaveReplay` é
do Take.

Durante uma transição automática, funções de transição e de troca de preview/program falham com
"Aguarde: uma transição está em andamento." Tente de novo depois.

**Transições.** Os 4 botões são os de Configurações › Transições e são gravados no preset:
`SetTransitionEffect` e `SetTransitionDuration` mudam o preset aberto (ele fica "modificado").
Um input com transição própria ("Transição ao entrar") usa ela em `QuickPlay` (`Fade` é sempre
um Fade); `Transition`, `TransitionN` e `StingerN` sempre usam o botão pedido. O nome de um botão segue o
tipo: se o botão "Merge" virar Stinger, `Transition&transition=Merge` passa a falhar. Um Stinger
sem vídeo, ou com o vídeo apagado do disco, roda como Fade com a mesma duração (no segundo caso,
o Take mostra um aviso ao operador).

## Abrir o Take por link

Um link `take://open?preset=<nome do preset>` abre o Take pelo navegador ou por outro programa,
sem token e sem a API ligada. É o botão "Entrar ao vivo" de um painel web:

```html
<a href="take://open?preset=Culto%20de%20domingo">Entrar ao vivo</a>
```

| Situação | O que acontece |
|---|---|
| Take fechado | Abre e carrega o preset com esse nome. |
| Take aberto, outro preset | A janela vem para frente e o preset é trocado, como na tela de presets. |
| Take aberto, o mesmo preset | Só traz a janela para frente (nada é recarregado). |
| Nome desconhecido, vazio, malformado ou sem `preset` | Abre ou traz o Take para frente e mostra a tela de presets. |
| Transmissão, gravação ou saída externa ligada | A janela vem para frente, o preset **não** é trocado e um aviso explica. |

- O nome é o que aparece na tela de presets, procurado entre os **presets recentes** deste
  computador (até 12), sem diferenciar maiúsculas. Com dois de mesmo nome, vale o aberto por
  último. O link nunca recebe caminho de arquivo.
- Escreva o nome com codificação de URL (`%20` ou `+` para espaço; `%2B` para um `+`). Nomes com
  mais de 120 caracteres ou com caracteres de controle são tratados como ausentes.
- O link só abre e escolhe o preset. Para transmitir, conecte na API e chame `StartStreaming`.
- O navegador pede confirmação antes de abrir o Take (na primeira vez ou sempre, conforme o
  navegador).

Como o sistema fica sabendo do esquema `take://`:

| Sistema | Registro |
|---|---|
| macOS | Vem no aplicativo (`CFBundleURLTypes`). Vale depois de abrir o Take uma vez. |
| Windows | O Take registra para o usuário atual cada vez que inicia (`HKEY_CURRENT_USER\Software\Classes\take`), sem pedir administrador. Vale o último Take aberto. |
| Linux | O atalho instalado (`app.take.studio.desktop`) declara `x-scheme-handler/take`. Se o Take não foi instalado por pacote, rode `xdg-mime default app.take.studio.desktop x-scheme-handler/take`. |

No Windows e no Linux o sistema inicia outro Take com o link; esse segundo processo entrega o
link ao Take que já está aberto e fecha em seguida, sem abrir outra janela. No Windows, o sistema
pode piscar o Take na barra de tarefas em vez de trazer a janela para frente.

## Webhooks

O caminho inverso (o Take chamando o seu sistema quando algo acontece, com corpo JSON assinado
por HMAC-SHA256) está em [WEBHOOKS.md](WEBHOOKS.md).

## Ainda não disponível

- Abrir pelo link um preset que não está nos recentes, e outros comandos (`take://plugin/<id>`).

- QR code no pareamento do app mobile (hoje: o código de 6 dígitos).
- Volume por bus, fade de volume e envio dos inputs da grade aos buses (hoje só os canais do mixer).
- `NextItem`/`PreviousItem` em inputs de plugin (ex.: estrofes do Meu Hinário).

## obs-websocket v5

Apps e plugins feitos para o OBS (Touch Portal, plugins de Stream Deck, Streamer.bot, Bitfocus
Companion no módulo do OBS, bots) controlam o Take sem mudar nada: o Take fala o protocolo
[obs-websocket 5](https://github.com/obsproject/obs-websocket/blob/master/docs/generated/protocol.md)
(JSON, `rpcVersion` 1, sem TLS: rede local).

### Como ligar

1. Em **Configurações › API e WebSocket**, ligue **Aceitar clientes do protocolo obs-websocket v5**.
2. No app, configure o servidor do OBS com o **endereço** do cartão (`ws://IP-do-computador:4455`;
   a porta pode ser trocada, de 1024 a 65535, desde que não seja a do WebSocket nem a do HTTP).
3. Como **senha**, use o token principal ou um [token extra](#permissões-por-token). O Take sempre
   exige senha. Quem entra com um token tem as permissões dele, lidas a cada pedido.

O cliente aparece em **Conectados agora** com o selo `obs-websocket` (o protocolo não manda o nome
do app). Revogar o token, gerar outro token principal ou **Desconectar** derruba a conexão com o
código 4011 (`SessionInvalidated`).

### Como o Take aparece para o app

| No OBS | No Take |
|---|---|
| Cena | Input da grade. O nome é o do input; do segundo nome repetido em diante, ganha ` (N)` com o número do input na grade (se outro input já tem esse nome, N sobe até achar um livre: os nomes nunca se repetem). O `sceneUuid` é fixo por input (não muda ao renomear). |
| Cena do program / preview | O que está no ar / no preview. Sem nada, `sceneName` e `sceneUuid` vêm como texto vazio (`""`), não `null`: na especificação são String. O modo estúdio está sempre ligado. |
| Ordem das cenas | Como no OBS, a lista vem de trás para frente: o último item é o primeiro input da grade. |
| Entrada de áudio | Canal do mixer (`inputKind` `take_audio_channel`). O `inputUuid` vem da posição do canal: reordenar os canais muda o uuid. |
| Transição | Um dos 4 botões de transição, com o mesmo nome (`Fade`, `Stinger 2`...). O `transitionUuid` vem do nome: acompanha o botão se ele mudar de lugar e muda se ele mudar de tipo. `transitionKind`: `cut_transition`, `fade_transition`, `take_merge_transition` (o Merge não existe no OBS), `wipe_transition`, `obs_stinger_transition`. |
| Transição atual | O botão 1: a que o Quick Play e o `TriggerStudioModeTransition` usam (um input com transição própria usa a dele). |
| Transmissão / gravação | As saídas do Take (as mesmas de **Transmitir** e **Gravar**). |

### Pedidos suportados

`requestType` diferencia maiúsculas, como no OBS. Pedido que não está aqui responde **204**
(`UnknownRequestType`); o Take nunca inventa uma resposta. A lista também sai em
`GetVersion.availableRequests`.

| Pedido | Permissão | O que faz no Take |
|---|---|---|
| `GetVersion` | Leitura | Versões e pedidos disponíveis (abaixo). |
| `GetStats` | Leitura | Mensagens da sessão; com as medidas do Take, também `cpuUsage`, `activeFps` e `averageFrameRenderTime`. Campos que o Take não mede ficam de fora. |
| `GetStudioModeEnabled` | Leitura | Sempre `true`. |
| `Sleep` | Leitura | Só dentro de um lote `SerialRealtime` (fora dele: 206). |
| `GetSceneList` | Leitura | Inputs, program e preview. |
| `GetCurrentProgramScene` / `GetCurrentPreviewScene` | Leitura | O input no ar / no preview. |
| `SetCurrentProgramScene` | Inputs | Corta direto para o input (`CutDirect`). |
| `SetCurrentPreviewScene` | Inputs | Põe o input no preview (`PreviewInput`). |
| `TriggerStudioModeTransition` | Inputs | Transição do preview para o program (`QuickPlay`). |
| `GetTransitionKindList` | Leitura | Os `transitionKind` que o Take tem. |
| `GetSceneTransitionList` | Leitura | Os 4 botões e a transição atual (`currentSceneTransitionName`/`Uuid`/`Kind`). |
| `GetCurrentSceneTransition` | Leitura | O botão 1. `transitionDuration` é `null` quando fixa (Cut; Stinger, cuja duração vem do vídeo). `transitionSettings` no formato do preset do Take (`wipeDirection` no Wipe; `video`, `cutPointUnit`, `cutPoint` e `audio` no Stinger) ou `null`. |
| `SetCurrentSceneTransition` | Inputs | Por `transitionName` (ou `transitionUuid`): o botão pedido **troca de lugar** com o botão 1 e passa a ser o do Quick Play; nenhum botão se perde. O preset fica modificado. |
| `SetCurrentSceneTransitionDuration` | Inputs | Duração do botão 1: `transitionDuration` de 50 a 20000 ms (faixa do OBS; fora: 402), ajustada a 100–10000. Num Cut ou Stinger: **604**. |
| `StartStream` / `StopStream` / `ToggleStream` | Transmissão | Liga e desliga a transmissão. |
| `StartRecord` / `StopRecord` / `ToggleRecord` | Transmissão | Liga e desliga a gravação (`StopRecord` traz `outputPath` quando o Take sabe o arquivo). |
| `GetStreamStatus` / `GetRecordStatus` | Leitura | `outputActive`, `outputDuration` (ms) e `outputTimecode`; na gravação, `outputPaused: false` (o Take não pausa). Bytes e reconexão ficam de fora. |
| `GetInputList` | Leitura | Os canais do mixer. Com `inputKind` diferente de `take_audio_channel`, lista vazia. |
| `GetInputMute` / `SetInputMute` / `ToggleInputMute` | Leitura / Áudio / Áudio | Mudo do canal. |
| `GetInputVolume` / `SetInputVolume` | Leitura / Áudio | Volume em `inputVolumeMul` ou `inputVolumeDb` (exatamente um dos dois). |

Cenas por `sceneName` ou `sceneUuid` (com os dois, vale o uuid); entradas por `inputName` ou
`inputUuid`. Respostas de erro seguem o OBS: campo faltando **300**, tipo errado **401**, texto
vazio **403**, não existe **600**, saída já ligada **500**, saída já desligada **501**, a ação
falhou no Take (transição em andamento, por exemplo) **702** com o motivo em `comment`.

- **Sem permissão:** o protocolo não tem um status de "proibido"; o Take responde **703**
  (`CannotAct`) com `comment` "Este token não tem a permissão …".
- **Volume:** `inputVolumeMul` de 0 a 20 ou `inputVolumeDb` de −100 a 26, como no OBS (fora disso:
  402; os dois juntos: 404; nenhum: 300). Dentro da faixa do OBS mas fora da do mixer do Take, o
  valor é limitado ao mínimo ou ao máximo do canal; `inputVolumeMul` 0 vira o mínimo.
- **`GetVersion`:** `obsVersion` é o nível de compatibilidade que o Take imita (`30.2.0`), não um
  OBS de verdade; `obsWebSocketVersion` `5.5.0`; `takeVersion` é a versão do Take;
  `supportedImageFormats` vem vazio (o Take não manda capturas por aqui).

### Eventos

Chegam a quem se identificou com o bit em `eventSubscriptions` (sem o campo: todos os de baixo
volume, `0x7FF`) **e** tem a permissão Leitura no token naquele momento. `Reidentify` (op 3) troca
a inscrição.

| Evento | Inscrição | Quando |
|---|---|---|
| `CurrentProgramSceneChanged` | Scenes (`1 << 2`) | Outro input foi ao ar (renomear ou mover o que está no ar não conta: isso sai em `SceneListChanged`). |
| `CurrentPreviewSceneChanged` | Scenes (`1 << 2`) | Outro input no preview (idem). |
| `SceneListChanged` | Scenes (`1 << 2`) | Inputs criados, apagados, renomeados ou reordenados. |
| `StreamStateChanged` | Outputs (`1 << 6`) | Transmissão ligou ou desligou (`OBS_WEBSOCKET_OUTPUT_STARTED` / `_STOPPED`). |
| `RecordStateChanged` | Outputs (`1 << 6`) | Gravação ligou ou desligou (com `outputPath` quando há). |
| `InputMuteStateChanged` | Inputs (`1 << 3`) | Mudo de um canal mudou. |
| `InputVolumeChanged` | Inputs (`1 << 3`) | Volume de um canal mudou. |
| `CurrentSceneTransitionChanged` | Transitions (`1 << 4`) | O botão 1 virou outra transição (outro tipo, ou `SetCurrentSceneTransition`). |
| `CurrentSceneTransitionDurationChanged` | Transitions (`1 << 4`) | A duração do botão 1 mudou (não sai quando ela é fixa). |

Os níveis medidos (`InputVolumeMeters`, de alto volume) não existem no Take.

### Lotes (`RequestBatch`, op 8)

- `executionType` 0 (`SerialRealtime`, padrão) e 2 (`Parallel`) rodam em série, na ordem (os
  pedidos do Take são instantâneos, o resultado é o mesmo); 1 (`SerialFrame`) responde **206** em
  cada pedido; −1 ou outro valor fecha a conexão com 4005.
- `haltOnFailure` para no primeiro pedido que falhar.
- `Sleep` com `sleepMillis` de 0 a 50000, sem travar o Take. Se a conexão cair no meio, o lote
  para e não responde.
- Até **64** pedidos por lote; acima disso a conexão fecha com 4005.
- Até **4** lotes em andamento por conexão (um `Sleep` longo prende o lote); um quinto fecha a
  conexão com 4005.

### Conexão e fechamento

- Só mensagens de texto JSON (subprotocolo `obswebsocket.json`); binário ou MsgPack fecha com 4002.
- O `Identify` (op 1) precisa chegar em até 5 s depois do `Hello`: sem ele, 4007; senha errada ou
  ausente, 4009; `rpcVersion` diferente de 1, 4010; outro pedido antes dele, 4007; `Identify`
  repetido, 4008.
- Até 32 clientes identificados (o próximo fecha com 4000) e 8 esperando o `Identify`. Mensagem de
  até 4 KB antes do `Identify` e 256 KB depois.
- Desligar o servidor fecha as conexões com 1001.
