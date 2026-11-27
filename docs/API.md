# API do 4clip

O 4clip pode ser controlado pela rede local: app de celular, Stream Deck, Bitfocus Companion,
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

1. No 4clip, abra **Configurações › API e WebSocket**.
2. Ligue o **Servidor WebSocket** e/ou a **API HTTP**. As portas podem ser trocadas (1024 a 65535).
3. Copie o **endereço** e o **token de acesso**. O aparelho precisa estar na mesma rede que o
   computador do 4clip.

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

As funções de plugins (`PluginAction` e as do [hinário](#hinário-meu-hinário)) usam a permissão
**Inputs**: mudam o que está no ar (a letra no telão), como `NextItem`. Não há uma permissão
"Hinário" à parte: quem pode trocar o program pode trocar a estrofe.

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
- O 4clip confere o token recebido contra todos os tokens, sempre todos e em tempo constante: o
  tempo de resposta não diz se um token existe.

## Parear o app mobile

O app 4clip Remoto ganha um token próprio sem ninguém digitar o token:

1. No 4clip, **Parear app mobile › Gerar código**. Aparece um QR code, o código de 6 dígitos (ex.:
   `482 913`), o endereço do WebSocket e a contagem regressiva. O servidor WebSocket precisa estar
   ligado.
2. O app lê o QR (ou o operador digita o código e o endereço), conecta ao WebSocket e, **sem
   token**, manda o código como primeira mensagem:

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

### O QR code

O QR leva um link `fourclip://` com tudo o que o app precisa para conectar:

```
fourclip://pair?host=192.168.0.10&port=4600&code=482913&name=MacBook%20da%20m%C3%ADdia&http=4601
```

| Parâmetro | Sempre? | Valor |
|---|---|---|
| `host` | sim | IP do computador na rede local (o mesmo do endereço mostrado no cartão) |
| `port` | sim | porta do WebSocket (o app usa 4600 se faltar) |
| `code` | sim | o código atual, só os 6 dígitos |
| `name` | quase sempre | nome do computador (o mesmo do [anúncio na rede](#achar-o-4clip-na-rede-mdns)), em UTF-8 com codificação de URL (`%20` para espaço). Fica de fora só se o link não couber no QR (nome com mais de ~100 caracteres) |
| `http` | só com a API HTTP ligada | porta da API HTTP (para os [snapshots](#snapshot-jpeg)) |

- O QR só aparece com o WebSocket ligado e um código valendo; some quando o código vence, é
  usado ou o WebSocket desliga. Sem rede (o único endereço é o `127.0.0.1`) também não há QR:
  o cartão pede para ligar o computador à rede. Trocar a porta ou ligar/desligar o HTTP muda o QR na hora.
- As portas são as que estão abertas de fato: um servidor ligado com a porta ocupada não entra.
- QR em modo byte, correção de erro M (até 15% danificado ainda lê), versões 1 a 10, preto sobre
  branco nos dois temas, com a margem branca de 4 módulos. Gerado pelo próprio 4clip
  (`src/core/QrCode`), sem biblioteca de fora.

| `code` do erro | Quando |
|---|---|
| `invalid_code` | nenhum código gerado, ou outro código |
| `code_expired` | o código certo, depois dos 5 minutos |
| `too_many_attempts` | 5 tentativas erradas no último minuto |
| `pairing_failed` | o 4clip não conseguiu guardar o token no cofre do sistema |

## Achar o 4clip na rede (mDNS)

Com o **Servidor WebSocket ligado**, o 4clip se anuncia na rede local por mDNS/DNS-SD (Bonjour),
para o app achar o computador sem digitar IP:

| | |
|---|---|
| Tipo do serviço | `_fourclip._tcp` |
| Nome da instância | o nome do computador, cortado em 63 bytes de UTF-8 (limite do DNS-SD) sem partir um caractere (se outro aparelho já usa o nome, o sistema acrescenta " (2)") |
| Porta (registro SRV) | a do WebSocket |
| TXT `name` | nome do computador (UTF-8, até 250 bytes), o mesmo do `host` do `hello` |
| TXT `protocol` | `1` (versão do protocolo da API, a mesma do `hello`) |
| TXT `version` | versão do 4clip (ex.: `0.1.0`) |
| TXT `http` | porta da API HTTP; só com o HTTP ligado |

- Desligar o WebSocket tira o anúncio; trocar a porta, ligar ou desligar o HTTP anuncia de novo.
  Fechar o 4clip tira o anúncio.
- Se o sistema recusa o anúncio, ou ele cai depois (o serviço de mDNS reiniciou), o 4clip tenta
  de novo a cada 5 s enquanto o WebSocket estiver ligado.
- Se o sistema aceita o anúncio mas não confirma o registro em 5 s, o 4clip trata o anúncio como
  **não confirmado** (`App.api.announcementUnconfirmed`, com aviso no log) e o cartão "Parear app
  mobile" em Configurações › API e WebSocket mostra um aviso. No macOS isso é a permissão
  **Rede local** negada ao 4clip: o `DNSServiceRegister` devolve sucesso, mas o mDNSResponder
  nunca responde e o `_fourclip._tcp` não aparece na rede (o app não acha o 4clip em "Na rede"). Para
  resolver, ligue o 4clip em Ajustes do Sistema › Privacidade e Segurança › Rede local. O QR e o
  código de pareamento continuam funcionando, porque levam o IP. Se a confirmação chega depois
  (o operador demorou a responder ao pedido de permissão), o aviso some.
- **Nome do computador:** no macOS, o nome de Ajustes › Geral › Sobre ("MacBook da mídia",
  o mesmo do Finder e do AirDrop); nas outras plataformas, o nome de rede da máquina.
- **Plataformas:** macOS (Bonjour do sistema); Windows 10 ou mais novo (mDNS do próprio
  Windows, `DnsServiceRegister`, sem instalar o Bonjour); Linux com o `avahi-daemon` rodando, se
  o 4clip foi compilado com o `avahi-client` (sem ele, ou com `-DFOURCLIP_WITH_AVAHI=OFF`, não há
  anúncio). Onde não há anúncio, o app acha o 4clip pelo QR ou pelo endereço digitado. **As versões
  de Windows e Linux ainda não foram compiladas nem testadas.** No Linux, nome repetido na rede
  vira "Nome #2" (regra do Avahi) em vez de " (2)".

```bash
dns-sd -B _fourclip._tcp            # lista os 4clips da rede
dns-sd -L "MacBook da mídia" _fourclip._tcp   # porta e TXT
```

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
{"type": "hello", "ok": true, "server": "4clip", "protocol": 1, "permissions": ["read", "inputs", "broadcast", "audio"],
 "project": "Evento de domingo", "host": "MacBook da mídia", "httpPort": 4601, "wsPort": 4600}
```

- `permissions`: o que este token pode no momento do `hello` (pode mudar depois, na tela).
- `project`, `host`, `httpPort` e `wsPort` só vêm para tokens com a permissão `read` (a mesma
  regra do `state` e dos eventos); sem ela, o `hello` termina em `permissions`.
- `project`: nome do preset aberto (`""` se nenhum). Muda com o evento [`project`](#4-eventos).
- `host`: nome do computador, o mesmo do [anúncio na rede](#achar-o-4clip-na-rede-mdns) e do QR.
- `httpPort`: porta da API HTTP, ou `null` com ela desligada (ou com a porta ocupada).
- `wsPort`: porta do WebSocket (`null` só no `state` pelo HTTP com o WebSocket desligado).

Sem `hello` a tempo, `hello` sem token, token errado ou qualquer outra mensagem antes do `hello`
(exceto `pair`): o 4clip fecha a conexão com o código **4001** e o motivo.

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
    "project": "Evento de domingo",
    "host": "MacBook da mídia",
    "httpPort": 4601,
    "wsPort": 4600,
    "program":  {"id": 1, "number": 1, "name": "Câmera Púlpito"},
    "preview":  {"id": 4, "number": 4, "name": "Boas-vindas"},
    "overlays": [null, {"id": 9, "number": 9, "name": "Logo da igreja"}, null],
    "ftb": false,
    "recording": true,
    "streaming": false,
    "multiCorder": false,
    "replay": true,
    "inputs": [
      {"id": 1, "number": 1, "name": "Câmera Púlpito", "kind": "camera", "state": "program"},
      {"id": 2, "number": 2, "name": "Câmera Geral", "kind": "camera", "state": "off"},
      {"id": 6, "number": 3, "name": "Congregação Centro", "kind": "stream", "state": "off", "signal": "live"},
      {"id": 7, "number": 4, "name": "Celular", "kind": "stream", "state": "off", "signal": "failed", "reason": "port_in_use"},
      {"id": 8, "number": 5, "name": "Contagem", "kind": "browser", "state": "off", "url": "http://localhost:3000/placar"},
      {"id": 9, "number": 6, "name": "Câmera NDI", "kind": "network", "state": "off", "signal": "lost"}
    ],
    "audio": {
      "channels": [
        {"number": 1, "id": 0, "device": "", "name": "Master", "master": true, "volume": 62, "volumeDb": -4.2, "muted": false, "buses": []},
        {"number": 2, "id": 1, "device": "default", "name": "Mic Púlpito", "master": false, "volume": 50, "volumeDb": -6, "muted": false, "buses": ["M", "A"]}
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
    ],
    "hymnal": {
      "presentation": "main", "hymnal": "Harpa Cristã", "number": 15, "title": "Conversão",
      "input": 12, "stanza": 2, "stanzas": 4, "chorus": false, "end": false,
      "text": "Oh! quão cego andei e perdido vaguei,",
      "lines": "Oh! quão cego andei e perdido vaguei,\nLonge, longe do meu Salvador!\n…",
      "hidden": false,
      "queue": [
        {"hymnal": "Harpa Cristã", "number": 15, "title": "Conversão", "current": true},
        {"hymnal": "Harpa Cristã", "number": 291, "title": "Rocha eterna", "current": false}
      ]
    },
    "bible": {
      "input": 14, "version": "BPM", "versionName": "[Nome da versão]",
      "reference": "Salmos 23:1–6", "book": "PSA", "chapter": 23, "start": 1, "end": 6,
      "verse": 2, "visible": true, "screen": 2, "screens": 6,
      "queue": [
        {"reference": "Salmos 23:1–6 · BPM", "current": true},
        {"reference": "João 3:16–18 · BPM", "current": false}
      ]
    },
    "scoreboard": {
      "input": 4, "match": "main", "sport": "football",
      "period": {"index": 2, "kind": "regular", "label": "2º tempo", "short": "2T"},
      "clock": {"visible": true, "running": true, "direction": "up", "ms": 4032000, "at": 1764531671000},
      "added": 3,
      "home": {"name": "Mocidade Sede", "short": "SED", "color": "#D92D20", "points": 2, "sets": 0, "shootout": 0},
      "away": {"name": "Mocidade Vila Nova", "short": "VNV", "color": "#1D4ED8", "points": 1, "sets": 0, "shootout": 0},
      "sets": [],
      "revision": 37
    }
  }
}
```

- `project`, `host`, `httpPort`, `wsPort`: os mesmos do [`hello`](#1-apresentação-hello).

- `program`, `preview` e cada item de `overlays`: o input ou `null`.
- `inputs`: na ordem da grade. `id` é estável (não muda ao reordenar); `number` é a posição na
  grade (1 = primeiro). `kind`: `camera`, `screen`, `network` (NDI), `stream` (SRT, RTMP, HLS...),
  `video`, `image`, `list`, `slides`, `title`, `browser`, `plugin`.
- `signal`: só nos inputs que recebem pela rede, `stream` e `network` (NDI), o sinal medido
  agora: `connecting` (ainda não chegou nada; no SRT listener, esperando quem envia; no NDI, a
  fonte ainda não respondeu), `live` (recebendo) ou `lost` (chegava e parou; o 4clip tenta
  reconectar se o input pede) ou `failed` (não tem como receber; o motivo vem em `reason`).
  Ao mudar, sai o evento `inputs`.
- `reason`: só com `signal` `failed`, e hoje só nos inputs `stream` (motivos de porta). `port_in_use`: a porta em que o input espera o sinal (SRT
  listener, `udp://@`, `rist://@`) está em uso por outro programa. `address_missing`: o SRT
  listener escuta numa interface só ("Escutar em") e esse endereço não está em nenhuma rede deste
  computador. Nos dois, o 4clip confere de novo a cada 2 s e, quando der para escutar, volta
  sozinho a `connecting`. Motivos novos podem
  aparecer: trate um `reason` desconhecido como falha genérica.
- `url`: só nos inputs `browser` (Navegador), o endereço da página como o operador digitou
  (http, https ou um arquivo deste computador). Para recarregar a página, `BrowserReload`.
- `state` de cada input é o tally: `program` (no ar, inclusive como overlay), `preview` ou `off`.
- `audio`: os canais do mixer na ordem da tela (`number` 1 = a primeira faixa da esquerda) e os
  cinco buses A–E (`name` vazio: o operador não deu nome; a tela mostra "Bus A"). `volume` é a
  escala do vMix (0–100; 100 = 0 dB; acima de 0 dB continua 100) e `volumeDb` o valor exato do
  fader. `buses` do canal são as marcas de envio (`M` = Master): um bus desligado pode estar
  marcado e só vale quando for ativado. O Master não tem envio. Os medidores não aparecem.
  `id` é o id estável do canal: não muda quando outro canal é removido do mixer (o `number`
  muda, porque segue a posição). `device` é o aparelho de entrada (`default` = a entrada
  escolhida no sistema; vazio no Master).
- `multiCorder`: o MultiCorder (um arquivo por input) está gravando. `replay`: o replay está
  guardando os últimos segundos do program (dá para usar `SaveReplay`).
- `transitions`: os 4 botões de transição do painel (Configurações › Transições), na ordem.
  `number` 1 é a transição padrão (a do Quick Play). `name` é o que `Transition` e os atalhos
  aceitam: o nome do tipo, numerado quando dois botões têm o mesmo tipo. `kind`: `Cut`, `Fade`,
  `Merge`, `Wipe` ou `Stinger`. `durationMs` é 0 no Cut; no Stinger é a configurada (a duração
  real vem do vídeo; sem o vídeo, o Stinger roda como Fade com essa duração).
- `hymnal`: só com o plugin **Meu Hinário** ativo e ao menos um input Hinário no preset (senão
  o campo não vem). É a apresentação principal (`presentation` `"main"`, a da janela Hinário);
  `input` é o id do primeiro input Hinário dela na grade (as funções `Hymn*` sem `input` agem
  nele). O hino atual (`hymnal`, `number`, `title`; os três `null` sem hino), a estrofe como o
  operador conta (`stanza` 1 = primeira; **o refrão não conta**: fica com o número da estrofe
  de antes, com `chorus: true`; `0` antes da primeira ou na tela final), `stanzas` (**sem o
  refrão**), `chorus` (é o refrão), `end` (tela final, vazia), `text` (**só a primeira linha**
  da estrofe atual, como no `hymn.changed`), `lines` (a estrofe atual inteira, linhas separadas
  por `\n`, sem o `*` do refrão; é o que mostrar como letra), `hidden` (letra
  oculta: "Parar" ou sem hino; o fundo continua no ar) e a fila do evento (`queue`, na ordem;
  `current` marca o hino atual; um hino que sumiu do cache vem com os campos `null`).
- `bible`: só com o plugin **Bíblia** ativo e ao menos um input Bíblia no preset (senão o campo
  não vem). A leitura é uma só por preset, compartilhada pelos inputs Bíblia; `input` é o
  primeiro input Bíblia da grade, e `screen`/`screens` contam as telas no visual dele (um
  versículo longo pode virar duas telas; outro input Bíblia pode ter outra conta). As ações sem
  `input` agem no Bíblia que está no ar (sem nenhum no ar, no primeiro da grade). `version`
  é a sigla e `versionName` o nome (vazio enquanto a versão carrega); `reference` sem a versão,
  com dois-pontos e meia-risca (`Salmos 23:1–6`); `book` é o código USFM (`PSA`, `JHN`); `verse`
  é o versículo atual (o primeiro número de um versículo combinado, como 28 em 28–29). Sem
  passagem, `version`, `versionName`, `reference`, `book`, `chapter`, `start`, `end` e `verse`
  vêm `null`. `visible`: o texto está na tela (falso em "Ocultar"; o fundo continua). `queue` é
  a fila do evento, na ordem, com a sigla da versão em `reference` e `current` na leitura atual.
- `scoreboard`: só com o plugin **Placar** ativo e ao menos um input Placar no preset (senão o
  campo não vem). O jogo é um só por preset (`match` `"main"`), mostrado por todos os inputs
  Placar; `input` é o Placar no ar (program, overlays, preview), senão o primeiro da grade.
  `sport`: `football`, `futsal`, `volleyball`, `basketball` ou `other`. `period.index` conta a
  partir de 0 na lista do esporte (intervalos, prorrogação e pênaltis inclusos); `kind`:
  `regular`, `break`, `extra`, `shootout` ou `end`; `label` e `short` no idioma do 4clip. **O
  relógio não é enviado a cada segundo:** `clock.ms` vale no instante `clock.at` (hora do sistema,
  em ms desde 1970); com `running`, some o tempo passado desde `at` (`direction` `down`: subtraia,
  parando em 0). `clock.visible` é falso nos períodos sem relógio (vôlei, intervalo, pênaltis,
  fim). `added`: acréscimos em minutos (0 sem acréscimos). `color` em hex. `sets` só no vôlei:
  os sets fechados, `[casa, visitante]` cada um. `revision` cresce a cada mudança do jogo.

### 4. Eventos

Depois do `hello`, o 4clip empurra eventos sempre que algo muda de fato (só para tokens com a
permissão `read`):

```json
{"type": "event", "event": "program", "data": {"input": {"id": 4, "number": 4, "name": "Boas-vindas"}}}
```

| `event` | `data` |
|---|---|
| `program` | `{"input": {...} \| null}` |
| `preview` | `{"input": {...} \| null}` |
| `overlays` | `{"overlays": [3 itens: {...} \| null]}` |
| `ftb` | `{"active": true \| false}` (Fade to Black) |
| `recording` | `{"active": true \| false}` |
| `streaming` | `{"active": true \| false}` |
| `multiCorder` | `{"active": true \| false}` |
| `replay` | `{"active": true \| false}`: o replay começou ou parou de guardar os últimos segundos |
| `inputs` | `{"inputs": [{"id", "number", "name", "kind", "signal"?, "reason"?, "url"?}]}`: a lista mudou (input novo, removido, renomeado, reordenado, editado), o `signal` de um input `stream` ou `network` (NDI) mudou ou o endereço (`url`) de um input `browser` mudou |
| `audio` | o mesmo `audio` do `state`: mudou volume, mudo, nome ou envio de um canal, ou um bus foi ligado, desligado ou renomeado (nunca pelos medidores) |
| `transitions` | `{"transitions": [...]}`, o mesmo do `state`: um botão de transição mudou de tipo ou de duração |
| `project` | `{"project": "Evento de domingo"}`: um preset foi aberto (sempre, mesmo com o nome igual: reabrir o mesmo ou outro com o mesmo nome também avisa, porque os inputs podem ser outros) ou o preset aberto foi renomeado (só quando o nome muda) |
| `hymnal` | `{"hymnal": {...} \| null}`: o `hymnal` do `state` mudou (estrofe, hino, letra oculta, fila); `null` quando o plugin é desativado ou o último input Hinário sai do preset |
| `bible` | `{"bible": {...} \| null}`: o `bible` do `state` mudou (versículo, tela, passagem, oculto, fila); `null` quando o plugin Bíblia é desativado ou o último input Bíblia sai do preset |
| `scoreboard` | `{"scoreboard": {...} \| null}`: o `scoreboard` do `state` mudou (pontos, período, relógio iniciado, pausado ou ajustado, acréscimos, times, esporte); nunca pelo relógio correndo; `null` quando o plugin Placar é desativado ou o último input Placar sai do preset |

Gravar, transmitir, o MultiCorder e o replay mudam quando o motor confirma, não no instante do
pedido.

**Eventos de plugins.** Um plugin ativo pode publicar eventos (ex.: o Meu Hinário publica
`hymn.changed`). Eles chegam com o **nome declarado pelo plugin**, sempre com ponto, então nunca
se confundem com os acima, e com o mesmo `data` do webhook (ver
[WEBHOOKS.md](WEBHOOKS.md#eventos)). Não entram no `state`. Plugin desativado não publica.
No `hymn.changed`, `presentation` diz de qual apresentação veio (`main` ou outra, quando o
telão e um retorno mostram hinos diferentes). `text` é a primeira linha da estrofe e `lines` a
estrofe inteira (o mesmo do `state.hymnal`); o refrão não conta em `stanza`/`stanzas`.

```json
{"type": "event", "event": "hymn.changed", "data": {"presentation": "main", "hymnal": "Harpa Cristã", "number": 15, "title": "…", "stanza": 2, "stanzas": 4, "chorus": false, "text": "…", "lines": "…\n…"}}
```

O plugin **Bíblia** publica `bible.changed` quando muda a passagem ou o versículo (não por parte
de um versículo dividido, nem ao ocultar/mostrar ou abrir o preset): `version` (sigla),
`reference` do versículo, sem a versão, `book`, `chapter`, `verse` e `text` (o versículo inteiro,
sem o número).

```json
{"type": "event", "event": "bible.changed", "data": {"version": "BPM", "reference": "João 3:16", "book": "JHN", "chapter": 3, "verse": 16, "text": "…"}}
```

O plugin **Placar** publica `scoreboard.changed` quando mudam os pontos, o período ou os times, ao
zerar e ao desfazer (`change`: `points`, `period`, `teams`, `reset` ou `undo`); nunca pelo relógio,
ao iniciar ou pausar, nem ao abrir o preset. `home`/`away` são as siglas e `period` o nome do
período no idioma do 4clip.

```json
{"type": "event", "event": "scoreboard.changed", "data": {"home": "SED", "away": "VNV", "homePoints": 2, "awayPoints": 1, "period": "2º tempo", "change": "points"}}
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
| `not_available` | (no `result` de uma função) a função depende de um plugin desativado: `{"type":"result","ok":false,"code":"not_available","error":"O plugin Meu Hinário está desativado (Configurações › Plugins)."}` |
| `invalid_code`, `code_expired`, `too_many_attempts`, `pairing_failed` | [pareamento](#parear-o-app-mobile) |

### Limites e fechamento

- Até **32** clientes autenticados ao mesmo tempo. Conexões que ainda não mandaram o `hello`
  não ocupam essas vagas: no máximo 8 esperam o `hello`, e a mais antiga sai (4001) quando chega
  outra. Mande o `hello` logo ao conectar.
- Antes do `hello`, mensagens de até **4 KB**; depois, até **64 KB**. Maiores fecham a conexão
  com o código 1009, já pelo cabeçalho do frame.
- O 4clip manda um ping do WebSocket a cada 15 s. Quem não responder até o ping seguinte é
  desconectado (bibliotecas WebSocket respondem sozinhas). Assim um aparelho que saiu da rede
  sem fechar não fica na lista.
- Depois que o 4clip fecha a conexão (Desconectar, token trocado, servidor desligado), nada mais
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

### Snapshot JPEG

Uma imagem pequena do program, do preview ou de um input, para mostrar no celular:

```
GET /api/v1/snapshot?target=program&w=480
GET /api/v1/snapshot?target=preview
GET /api/v1/snapshot?input=id:4&w=240
GET /api/v1/snapshot?input=3
```

```bash
curl -H "Authorization: Bearer stk_..." -o program.jpg "http://192.168.0.10:4601/api/v1/snapshot?target=program"
```

| Parâmetro | Valor |
|---|---|
| `target` | `program` ou `preview` |
| `input` | em vez de `target`: o [input](#o-parâmetro-input) (`id:4`, a posição na grade ou o nome) |
| `w` | largura em pixels (número positivo); padrão 480. Sobe para o próximo degrau: 160, 320, 480 ou 640 (acima de 640, 640). A altura sai em 16:9 (480 → 270; `w=200` → 320×180) |
| `token` | como no resto da API, se não der para mandar o cabeçalho `Authorization: Bearer` |

Só `GET`, com a permissão **Leitura** (`read`).

| Status | Corpo | Quando |
|---|---|---|
| 200 | JPEG (`Content-Type: image/jpeg`, `Cache-Control: no-store`), qualidade 70 | há um quadro recente |
| 503 + `Retry-After: 1` | `{"ok": false, "error": "Ainda sem imagem deste alvo; tente de novo em instantes."}` | primeiro pedido desse alvo: o 4clip passou a gerar a imagem; tente de novo em 1 s |
| 503 + `Retry-After: 30` | `{"ok": false, "code": "not_available", "error": "Este motor de vídeo não gera imagens."}` | motor simulado (sem libobs) |
| 400 | `{"ok": false, "error": "Alvo desconhecido: …"}` | `target` diferente de program/preview, sem `target` nem `input`, `w` que não é número positivo |
| 404 | `{"ok": false, "error": "Input não encontrado: id:99"}` | o input não existe |
| 401 / 403 | como no resto da API | sem token / sem `read` |
| 405 + `Allow: GET` | `{"ok": false, "error": "Use GET."}` | outro método (POST incluído) |

**Feito para ser pedido várias vezes por segundo, sem pesar no vídeo:**

- A imagem vem das miniaturas que o 4clip já desenha para a grade (320×180 no motor libobs, 10
  por segundo), não de uma captura nova a cada pedido. Larguras acima de 320 são ampliadas
  dessa miniatura.
- O 4clip guarda a imagem mais recente de cada alvo e responde dela na hora. O JPEG de cada
  degrau de largura é feito uma vez por quadro novo (por isso os degraus: larguras quaisquer
  não forçam uma codificação nova a cada pedido).
- Program e preview ficam sendo desenhados enquanto alguém pede (a tela já os desenha). Um
  **input** só é desenhado quando a imagem guardada dele tem mais de **1 s**: o pedido recebe a
  guardada na hora e o 4clip desenha uma nova para o próximo pedido. Assim, miniaturas pedidas a
  cada 2 s custam um desenho a cada 2 s, não 10 por segundo. A imagem de um input pode ter até o
  intervalo entre dois pedidos de atraso.
- Só os alvos pedidos nos **últimos 5 s** são desenhados. Quando ninguém mais pede, o 4clip para
  de desenhá-los (se a tela do operador também não mostra aquele input) e esquece a imagem: um
  pedido depois disso recebe 503 de novo, nunca uma imagem velha.
- Ritmo pensado para o app: program e preview 2 a 5 vezes por segundo, miniaturas da grade a
  cada ~2 s.

### Respostas

| Status | Corpo | Quando |
|---|---|---|
| 200 | `{"ok": true}` (ou o estado) | deu certo |
| 400 | `{"ok": false, "error": "..."}` | a função falhou (nome, input ou parâmetro inválido, transição em andamento...) |
| 401 | `{"ok": false, "error": "Token de acesso ausente ou inválido."}` | sem token ou token errado |
| 403 | `{"ok": false, "code": "forbidden", "error": "..."}` | o token não tem a permissão da função (ou `read`, no `state`) |
| 400 | `{"ok": false, "code": "not_available", "error": "..."}` | a função depende de um plugin desativado ([hinário](#hinário-meu-hinário), `PluginAction`) |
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
| `OverlayInput1` … `OverlayInput3` | `input` (opcional; padrão: o do preview) | `inputs` | Liga o input no overlay; se ele já está lá, desliga. |
| `OverlayInput1In` … `OverlayInput3In` | `input` (opcional; padrão: o do preview) | `inputs` | Liga o input no overlay (se já está, nada muda). |
| `OverlayInput1Out` … `OverlayInput3Out` | | `inputs` | Desliga o overlay. |
| `OverlayInputAllOff` | | `inputs` | Desliga todos os overlays. |
| `OverlayInput4`, `OverlayInput4In`, `OverlayInput4Out` | | `inputs` | Sempre falham com `"O overlay 4 não existe: o 4clip tem os overlays 1 a 3."` (versões até a 0.2.3 tinham 4 canais, como o vMix). |
| `FadeToBlack` | | `inputs` | Liga/desliga o Fade to Black. |
| `StartRecording` | | `broadcast` | Começa a gravar (se já grava, nada muda). Falha se a gravação não está configurada. |
| `StopRecording` | | `broadcast` | Para a gravação, **sem pedir confirmação** ao operador. |
| `StartStreaming` | | `broadcast` | Começa a transmitir. Falha se nenhum destino está pronto (ex.: sem chave). |
| `StopStreaming` | | `broadcast` | Para a transmissão, **sem pedir confirmação** ao operador. |
| `StartMultiCorder` | | `broadcast` | Começa o MultiCorder: cada input marcado em Configurações › Gravação num arquivo próprio (input só de áudio em WAV; se já grava, nada muda). Falha sem inputs marcados ou sem pasta. |
| `StopMultiCorder` | | `broadcast` | Para o MultiCorder, **sem pedir confirmação** ao operador. A gravação do program continua. |
| `SaveReplay` | | `broadcast` | Grava os últimos segundos guardados pelo replay na pasta das gravações (como a tecla F9). Falha com o replay desligado ou com o replay anterior ainda sendo salvo. |
| `NextItem` | `input` (opcional; padrão: o que está no ar) | `inputs` | Próximo item da Lista, próxima página dos Slides ou a ação "próxima" de um input de plugin (ex.: próxima tela do Hinário). |
| `PreviousItem` | `input` (opcional; padrão: o que está no ar) | `inputs` | Item ou página anterior, ou a ação "anterior" de um input de plugin. |
| `FirstItem` | `input` (opcional; padrão: o que está no ar) | `inputs` | Reiniciar: volta ao primeiro item da Lista (já nele, recomeça o item), à primeira página dos Slides ou roda a ação "primeira" de um input de plugin (ex.: primeira tela do Hinário). |

`NextItem`, `PreviousItem` e `FirstItem` fazem o mesmo que as setas → / ← e a tecla Home do
teclado. Sem `input`: o input
do program; se ele não é Lista nem Slides, o input de plugin que estiver no ar (program,
overlays ou preview, nessa ordem; ex.: a letra do Hinário num overlay por cima da câmera).
Com `input`: aquele input; se é de um plugin cujo tipo declara próxima/anterior/primeira, a ação vai ao
plugin, senão anda na Lista ou nos Slides. Um input que não tem itens não muda, e a resposta
continua `ok` (como a tecla). A próxima/anterior que o tipo de input do plugin declara vale aqui
mesmo que a ação não seja liberada para `PluginAction` (`Action::remote`): é a mesma navegação
das setas, com a permissão `inputs`. Sem nada no program a resposta é o erro "Nenhum input no ar.".
| `BrowserReload` | `input` | `inputs` | Recarrega a página de um input Navegador (sem cache), no ar ou não, sem refazer a fonte: o input no ar não pisca para o preto. Vale também durante uma transição. Falha se o input não é Navegador. |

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
| `BusAAudio` … `BusEAudio` | | Liga/desliga o bus (Configurações › Áudio › Ativo). Desligar falha como em `BusAAudioOff`. |
| `BusAAudioOn` … `BusEAudioOff` | | Liga / desliga o bus (se já está, nada muda). Desligar um bus que leva o som de uma transmissão no ar, ou de gravação, MultiCorder ou replay ativos, falha com o motivo e o bus continua ligado. |

- Os buses são A–E: a libobs mistura até 6 saídas, o Master e 5 buses (o vMix tem A–G).
- Não há volume por bus (`SetBusAVolume` do vMix) nem fade de volume (`SetVolumeFade`): a libobs
  não tem volume por mixagem; o nível de um canal num bus é o do fader dele. O volume e o mudo
  do Master também valem nos buses.
- A transmissão (cada destino) e a gravação (com o MultiCorder e o replay) usam o Master, a
  menos que escolham um bus em Configurações › Transmissão e Configurações › Gravação ("Mixagem
  do áudio"). Um bus escolhido que está desligado leva a saída ao Master. O limiter do Master não
  vale nos buses. Um bus também toca na saída física escolhida em Configurações › Áudio ou nos
  fones.

### Hinário (Meu Hinário)

Controle do plugin **Meu Hinário** (Configurações › Plugins), o mesmo da aba Hinário e da janela
Hinário. Todas exigem a permissão `inputs`, menos `HymnSearch` (só lê: permissão `read`). Com o
plugin desativado, respondem `not_available`.

| Função | Parâmetros | O que faz |
|---|---|---|
| `HymnNext` / `HymnPrevious` | `input` (opcional) | Próxima / tela anterior (como → / ←). Com a letra oculta, a primeira chamada só mostra a tela onde parou. No fim do hino, falha ("Nada a fazer"). |
| `HymnFirst` | `input` (opcional) | Volta à primeira tela do hino. |
| `HymnStanza` | `value`, `input` (opcional) | Vai para a estrofe `value` (1 = primeira, contada como no `state`: o refrão não conta) ou para o refrão (`value=chorus`) e mostra a letra. Estrofe que não existe falha. |
| `HymnHide` / `HymnShow` / `HymnToggle` | `input` (opcional) | Oculta / mostra / alterna a letra (o fundo continua no ar). |
| `HymnOpen` | `number`, `hymnal` (opcional), `input` (opcional) | Abre o hino na apresentação principal (primeira tela, letra visível) e o põe na fila, como "Apresentar" na janela Hinário. |
| `HymnQueueAdd` | `number`, `hymnal` (opcional), `input` (opcional) | Põe o hino no fim da fila (já estando nela, nada muda e dá certo). |
| `HymnQueueNext` / `HymnQueuePrevious` | `input` (opcional) | Próximo / anterior hino da fila, na primeira tela. Sem próximo, falha. |
| `HymnQueueRemove` | `index`, `input` (opcional) | Tira da fila o hino da posição `index` (0 = o primeiro, na ordem do `state.hymnal.queue`). O hino aberto (`current: true`) não sai: abra outro antes. |
| `HymnQueueMove` | `from`, `to`, `input` (opcional) | Leva o hino da posição `from` para a posição `to` (os outros andam uma casa). `from` igual a `to` dá certo sem mudar nada. |
| `HymnSearch` | `query`, `hymnal` (opcional), `limit` (opcional, padrão 20, máximo 50) | Procura hinos pelo título ou pelo número e devolve a lista (ver abaixo). Não muda nada. |

**`HymnSearch`** procura no mesmo Meu Hinário deste computador que o `HymnOpen` usa (sem
internet), sem diferenciar maiúsculas nem acentos (`graca` acha "Graça"): por trecho do título e
pelo número (`015` é 15). Ordem: número igual ao pedido, título que começa com o texto, título que
contém o texto, número que começa com os dígitos (`12` acha também o 120); empate fica na ordem
do repertório (hinário, número). `hymnal` filtra como no `HymnOpen`. `limit` acima de 50 vale 50;
`limit` que não é um número inteiro ≥ 1 falha (`O parâmetro limit tem que ser um número inteiro a
partir de 1.`). Sem `query`, falha (`Esta função precisa do parâmetro query.`). O 4clip guarda em
memória o índice dos títulos e só relê o disco quando o cache do Meu Hinário muda, então dá para
buscar a cada tecla. A resposta traz `results`
(lista vazia quando nada casa), ao lado de `ok`: no WebSocket, dentro do `result`; no HTTP, no
JSON da resposta. Cada item tem os dados para abrir o hino com `HymnOpen` ou pô-lo na fila com
`HymnQueueAdd`:

| Campo | |
|---|---|
| `hymnal` | nome do hinário (o mesmo de `state.hymnal.hymnal`; serve de `hymnal` no `HymnOpen`) |
| `number` | número do hino no hinário |
| `title` | título |

```json
{"type": "function", "id": "12", "name": "HymnSearch", "params": {"query": "graca", "limit": 5}}
{"type": "result", "id": "12", "ok": true, "results": [
  {"hymnal": "Harpa Cristã", "number": 12, "title": "Graça Excelsa"},
  {"hymnal": "Harpa Cristã", "number": 1, "title": "Chuvas de Graça"}
]}
```

```bash
curl -H "Authorization: Bearer stk_..." "http://192.168.0.10:4601/api/v1/function?name=HymnSearch&query=gra%C3%A7a"
# {"ok": true, "results": [{"hymnal": "Harpa Cristã", "number": 12, "title": "Graça Excelsa"}, ...]}
```

**Posições da fila** (`index`, `from`, `to`): número inteiro a partir de 0, na ordem do
`state.hymnal.queue`. Sem `input` (ou com `input` vazio, ou com o mesmo input de
`state.hymnal.input`), a função age na fila do `state.hymnal` e o 4clip confere a posição antes,
com o motivo no erro:

| Caso | `error` |
|---|---|
| não é número inteiro ≥ 0 | `O parâmetro index tem que ser uma posição da fila: um número inteiro a partir de 0.` |
| fora da fila | `A posição 5 não existe: a fila do Hinário tem 2 hinos (posições 0 a 1).` (fila vazia: `… a fila do Hinário está vazia.`) |

O hino aberto (`current: true`) não sai da fila: essa regra é do plugin, que recusa o pedido com
`Não foi possível tirar da fila a posição 0: ela não existe ou é o hino aberto.` Com `input` de
outra apresentação, o 4clip só confere o formato, e o plugin recusa a posição que não existe com a
mesma mensagem, ou, no `HymnQueueMove`, com `Não foi possível mover o hino da posição 2 para a 9:
uma das duas não existe na fila.` Depois de tirar ou mover,
o `state.hymnal.queue` muda e sai o evento `hymnal`.

```json
{"type": "function", "id": "13", "name": "HymnQueueMove", "params": {"from": 2, "to": 0}}
{"type": "function", "id": "14", "name": "HymnQueueRemove", "params": {"index": 1}}
```

- **A fila** (listar) vem no [`state`](#3-pedir-o-estado), em `hymnal.queue`, e muda pelo evento
  `hymnal`; pôr, tirar e reordenar: `HymnQueueAdd`, `HymnQueueRemove`, `HymnQueueMove`.
- **`input`**: o input Hinário (como no [parâmetro `input`](#o-parâmetro-input)); sem ele, o
  do `state.hymnal` (`hymnal.input`, a apresentação principal), para a função mexer no que o
  app está mostrando; sem `state.hymnal`, o Hinário que está no ar. Um input que não é Hinário
  falha. Atalhos e gatilhos (sem a API) continuam agindo no Hinário que está no ar.
- **`number`** é o número do hino no hinário. **`hymnal`** escolhe o hinário pelo nome ou título
  ("Harpa Cristã", sem diferenciar maiúsculas) ou pelo id; sem ele, vale o hinário do hino atual
  e, se o número não existe nele, o primeiro hinário que tem esse número.
- O hino é procurado **no Meu Hinário deste computador** (hinários marcados offline e hinos já
  abertos ou na fila), sem internet, para responder na hora. Hino que não está lá falha com
  "Hino 15 não encontrado no Meu Hinário deste computador…": abra-o uma vez pela janela Hinário
  ou marque o hinário como offline.
- Todas mexem na apresentação do input escolhido; sem `input`, na principal (a da janela
  Hinário e do `state.hymnal`). `HymnOpen&number=15&input=id:12` abre o hino na apresentação
  do input 12.
- `number` aceita zeros à esquerda (`015` é o hino 15).
- O evento [`hymn.changed`](#4-eventos) sai quando o hino ou a estrofe mudam; o evento `hymnal`
  quando qualquer coisa do `state.hymnal` muda.

```json
{"type": "function", "id": "9", "name": "HymnStanza", "params": {"value": 2}}
{"type": "function", "id": "10", "name": "HymnOpen", "params": {"number": 15, "hymnal": "Harpa Cristã"}}
{"type": "result", "id": "11", "ok": false, "code": "not_available", "error": "O plugin Meu Hinário está desativado (Configurações › Plugins)."}
```

```bash
curl -H "Authorization: Bearer stk_..." "http://192.168.0.10:4601/api/v1/function?name=HymnQueueAdd&number=291"
```

### Ações de plugins (`PluginAction`)

Uma ação de um plugin ativo, pelo id (o mesmo dos atalhos e gatilhos), para plugins que ainda
não têm funções com nome próprio. Só as ações que o plugin liberou para a API
(`plugin::Action::remote`): o que só faz sentido na frente do computador (abrir uma janela) fica
de fora, e as ações dos plugins instalados (de processo separado) ainda não são liberadas.

| Função | Parâmetros | Permissão | O que faz |
|---|---|---|---|
| `PluginAction` | `action` (id, ex.: `meuhinario.next`), `input` (opcional), e os parâmetros da ação | `inputs` | Roda a ação. Vão ao plugin, como texto, só os parâmetros que a ação declara (`meuhinario.stanza`: `value`); os outros são ignorados (`action=meuhinario.next&value=1` avança normalmente). Sem `input`, o plugin escolhe (o input dele no ar). Ação de plugin desativado (ou que não existe): `not_available`. Ação não liberada para a API: falha ("não pode ser disparada pela API"). Plugin sem nada a fazer: falha. |

O id vai em `action`, e não em `name`, porque no HTTP `name` já é o nome da função.

```
GET /api/v1/function?name=PluginAction&action=meuhinario.stanza&value=chorus
```

Ações do Meu Hinário: `meuhinario.next`, `.previous`, `.first`, `.present`, `.stop`, `.toggle`,
`.nextHymn`, `.previousHymn` (sem parâmetros) e, só pela API, `.stanza` (`value`), `.open` e
`.queueAdd` (`number`, `hymnal`), `.queueRemove` (`index`) e `.queueMove` (`from`, `to`).
`.openWindow` existe para atalhos e gatilhos, mas não pela API. A busca não é uma ação (não muda
nada): só pela função `HymnSearch`.

Ações da Bíblia (plugin Bíblia): `biblia.next`, `.previous` (andam uma tela: o versículo, ou a
parte seguinte de um versículo dividido; param no fim da passagem), `.first`, `.present`,
`.stop`, `.toggle`, `.nextPassage`, `.previousPassage` (sem parâmetros) e, só pela API,
`.open` e `.queueAdd` (`reference`, como o operador digita: `Sl 23.1-3`, `Jo 3:16`, `Salmos 23`;
`version`, a sigla ou o id de uma versão baixada, opcional: sem ela, a da leitura atual ou a
primeira baixada), `.queueRemove` (`index`, na ordem do `state.bible.queue`; a leitura atual não
sai), `.queueMove` (`from`, `to`) e `.verse` (`value`, o número do versículo dentro da passagem).
Referência que não se entende, faixa entre capítulos ou versão não baixada: falha. Versão
baixada mas ainda não carregada na memória (logo depois de abrir o 4clip): a primeira chamada
falha e começa a carga; repita em seguida.
`.openWindow` existe para atalhos e gatilhos, mas não pela API. A busca por palavra não está na
API.

```
GET /api/v1/function?name=PluginAction&action=biblia.open&reference=Jo%203:16&version=BPM
```

Ações do Placar (plugin Placar; um jogo por preset, então `input` só importa para a resposta: sem
input Placar no preset, a função falha): `placar.homePlus`, `.awayPlus`, `.homeMinus`,
`.awayMinus`, `.homePlus2`, `.homePlus3`, `.awayPlus2`, `.awayPlus3` (pontos; nos pênaltis vão
para os pênaltis, no vôlei para o set atual; nunca abaixo de 0), `.clockToggle`, `.clockStart`,
`.clockPause`, `.nextPeriod`, `.previousPeriod` (pausam o relógio e o levam ao começo do
período; `.nextPeriod` não entra em prorrogação nem pênaltis), `.addedPlus`, `.addedMinus`
(acréscimos, só com relógio progressivo), `.undo` e `.reset` (zera pontos, período e relógio sem
confirmação; os times ficam; `.undo` volta) e, só pela API, `.setScore` (`team`: `home` ou
`away`; `value`: os pontos), `.setClock` (`value`: o relógio como mostrado, `32:10`, ou em
segundos), `.setPeriod` (`value`: 1 = o primeiro período da lista, intervalos, prorrogação e
pênaltis inclusos) e `.setAdded` (`value`: 0–30 minutos). Parâmetro inválido: falha.
`.openWindow` existe para atalhos e gatilhos, mas não pela API. Funções com nome próprio
(`Score*`) ficam para quando o app do celular ganhar a tela de placar.

```
GET /api/v1/function?name=PluginAction&action=placar.setClock&value=32:10
```

`StartMultiCorder` e `StopMultiCorder` têm os nomes das funções do vMix. O vMix não tem um
"salvar replay" de um passo só (lá se marca entrada e saída e se exporta), então `SaveReplay` é
do 4clip.

Durante uma transição automática, funções de transição e de troca de preview/program falham com
"Aguarde: uma transição está em andamento." Tente de novo depois.

**Transições.** Os 4 botões são os de Configurações › Transições e são gravados no preset:
`SetTransitionEffect` e `SetTransitionDuration` mudam o preset aberto (ele fica "modificado").
Um input com transição própria ("Transição ao entrar") usa ela em `QuickPlay` (`Fade` é sempre
um Fade); `Transition`, `TransitionN` e `StingerN` sempre usam o botão pedido. O nome de um botão segue o
tipo: se o botão "Merge" virar Stinger, `Transition&transition=Merge` passa a falhar. Um Stinger
sem vídeo, ou com o vídeo apagado do disco, roda como Fade com a mesma duração (no segundo caso,
o 4clip mostra um aviso ao operador).

## Abrir o 4clip por link

Um link `fourclip://open?preset=<nome do preset>` abre o 4clip pelo navegador ou por outro programa,
sem token e sem a API ligada. É o botão "Entrar ao vivo" de um painel web:

```html
<a href="fourclip://open?preset=Culto%20de%20domingo">Entrar ao vivo</a>
```

| Situação | O que acontece |
|---|---|
| 4clip fechado | Abre e carrega o preset com esse nome. |
| 4clip aberto, outro preset | A janela vem para frente e o preset é trocado, como na tela de presets. |
| 4clip aberto, o mesmo preset | Só traz a janela para frente (nada é recarregado). |
| Nome desconhecido, vazio, malformado ou sem `preset` | Abre ou traz o 4clip para frente e mostra a tela de presets. |
| Transmissão, gravação ou saída externa ligada | A janela vem para frente, o preset **não** é trocado e um aviso explica. |

- O nome é o que aparece na tela de presets, procurado entre os **presets recentes** deste
  computador (até 12), sem diferenciar maiúsculas. Com dois de mesmo nome, vale o aberto por
  último. O link nunca recebe caminho de arquivo.
- Escreva o nome com codificação de URL (`%20` ou `+` para espaço; `%2B` para um `+`). Nomes com
  mais de 120 caracteres ou com caracteres de controle são tratados como ausentes.
- O link só abre e escolhe o preset. Para transmitir, conecte na API e chame `StartStreaming`.
- `fourclip://show` só abre o 4clip ou traz a janela para frente: nenhum preset é aberto e
  nenhuma tela muda. É o link que o Meu Hinário usa para devolver a pessoa ao 4clip depois de
  autorizar o plugin.
- O navegador pede confirmação antes de abrir o 4clip (na primeira vez ou sempre, conforme o
  navegador).

Como o sistema fica sabendo do esquema `fourclip://`:

| Sistema | Registro |
|---|---|
| macOS | Vem no aplicativo (`CFBundleURLTypes`). Vale depois de abrir o 4clip uma vez. |
| Windows | O 4clip registra para o usuário atual cada vez que inicia (`HKEY_CURRENT_USER\Software\Classes\fourclip`), sem pedir administrador. Vale o último 4clip aberto. |
| Linux | O atalho instalado (`io.fourclip.studio.desktop`) declara `x-scheme-handler/fourclip`. Se o 4clip não foi instalado por pacote, rode `xdg-mime default io.fourclip.studio.desktop x-scheme-handler/fourclip`. |

No Windows e no Linux o sistema inicia outro 4clip com o link; esse segundo processo entrega o
link ao 4clip que já está aberto e fecha em seguida, sem abrir outra janela. No Windows, o sistema
pode piscar o 4clip na barra de tarefas em vez de trazer a janela para frente.

## Webhooks

O caminho inverso (o 4clip chamando o seu sistema quando algo acontece, com corpo JSON assinado
por HMAC-SHA256) está em [WEBHOOKS.md](WEBHOOKS.md).

## Ainda não disponível

- Abrir pelo link um preset que não está nos recentes, e outros comandos (`fourclip://plugin/<id>`).

- Buscar hino na internet pela API (hoje: `HymnSearch` no que já está no computador).
- Anúncio mDNS no Windows e no Linux conferido em máquina de verdade (escrito, ainda não
  compilado nem testado).
- Volume por bus, fade de volume e envio dos inputs da grade aos buses (hoje só os canais do mixer).

## obs-websocket v5

Apps e plugins feitos para o OBS (Touch Portal, plugins de Stream Deck, Streamer.bot, Bitfocus
Companion no módulo do OBS, bots) controlam o 4clip sem mudar nada: o 4clip fala o protocolo
[obs-websocket 5](https://github.com/obsproject/obs-websocket/blob/master/docs/generated/protocol.md)
(JSON, `rpcVersion` 1, sem TLS: rede local).

### Como ligar

1. Em **Configurações › API e WebSocket**, ligue **Aceitar clientes do protocolo obs-websocket v5**.
2. No app, configure o servidor do OBS com o **endereço** do cartão (`ws://IP-do-computador:4455`;
   a porta pode ser trocada, de 1024 a 65535, desde que não seja a do WebSocket nem a do HTTP).
3. Como **senha**, use o token principal ou um [token extra](#permissões-por-token). O 4clip sempre
   exige senha. Quem entra com um token tem as permissões dele, lidas a cada pedido.

O cliente aparece em **Conectados agora** com o selo `obs-websocket` (o protocolo não manda o nome
do app). Revogar o token, gerar outro token principal ou **Desconectar** derruba a conexão com o
código 4011 (`SessionInvalidated`).

### Como o 4clip aparece para o app

| No OBS | No 4clip |
|---|---|
| Cena | Input da grade. O nome é o do input; do segundo nome repetido em diante, ganha ` (N)` com o número do input na grade (se outro input já tem esse nome, N sobe até achar um livre: os nomes nunca se repetem). O `sceneUuid` é fixo por input (não muda ao renomear). |
| Cena do program / preview | O que está no ar / no preview. Sem nada, `sceneName` e `sceneUuid` vêm como texto vazio (`""`), não `null`: na especificação são String. O modo estúdio está sempre ligado. |
| Ordem das cenas | Como no OBS, a lista vem de trás para frente: o último item é o primeiro input da grade. |
| Entrada de áudio | Canal do mixer (`inputKind` `fourclip_audio_channel`). O `inputUuid` vem da posição do canal: reordenar os canais muda o uuid. |
| Transição | Um dos 4 botões de transição, com o mesmo nome (`Fade`, `Stinger 2`...). O `transitionUuid` vem do nome: acompanha o botão se ele mudar de lugar e muda se ele mudar de tipo. `transitionKind`: `cut_transition`, `fade_transition`, `fourclip_merge_transition` (o Merge não existe no OBS), `wipe_transition`, `obs_stinger_transition`. |
| Transição atual | O botão 1: a que o Quick Play e o `TriggerStudioModeTransition` usam (um input com transição própria usa a dele). |
| Transmissão / gravação | As saídas do 4clip (as mesmas de **Transmitir** e **Gravar**). |

### Pedidos suportados

`requestType` diferencia maiúsculas, como no OBS. Pedido que não está aqui responde **204**
(`UnknownRequestType`); o 4clip nunca inventa uma resposta. A lista também sai em
`GetVersion.availableRequests`.

| Pedido | Permissão | O que faz no 4clip |
|---|---|---|
| `GetVersion` | Leitura | Versões e pedidos disponíveis (abaixo). |
| `GetStats` | Leitura | Mensagens da sessão; com as medidas do 4clip, também `cpuUsage`, `activeFps` e `averageFrameRenderTime`. Campos que o 4clip não mede ficam de fora. |
| `GetStudioModeEnabled` | Leitura | Sempre `true`. |
| `Sleep` | Leitura | Só dentro de um lote `SerialRealtime` (fora dele: 206). |
| `GetSceneList` | Leitura | Inputs, program e preview. |
| `GetCurrentProgramScene` / `GetCurrentPreviewScene` | Leitura | O input no ar / no preview. |
| `SetCurrentProgramScene` | Inputs | Corta direto para o input (`CutDirect`). |
| `SetCurrentPreviewScene` | Inputs | Põe o input no preview (`PreviewInput`). |
| `TriggerStudioModeTransition` | Inputs | Transição do preview para o program (`QuickPlay`). |
| `GetTransitionKindList` | Leitura | Os `transitionKind` que o 4clip tem. |
| `GetSceneTransitionList` | Leitura | Os 4 botões e a transição atual (`currentSceneTransitionName`/`Uuid`/`Kind`). |
| `GetCurrentSceneTransition` | Leitura | O botão 1. `transitionDuration` é `null` quando fixa (Cut; Stinger, cuja duração vem do vídeo). `transitionSettings` no formato do preset do 4clip (`wipeDirection` no Wipe; `video`, `cutPointUnit`, `cutPoint` e `audio` no Stinger) ou `null`. |
| `SetCurrentSceneTransition` | Inputs | Por `transitionName` (ou `transitionUuid`): o botão pedido **troca de lugar** com o botão 1 e passa a ser o do Quick Play; nenhum botão se perde. O preset fica modificado. |
| `SetCurrentSceneTransitionDuration` | Inputs | Duração do botão 1: `transitionDuration` de 50 a 20000 ms (faixa do OBS; fora: 402), ajustada a 100–10000. Num Cut ou Stinger: **604**. |
| `StartStream` / `StopStream` / `ToggleStream` | Transmissão | Liga e desliga a transmissão. |
| `StartRecord` / `StopRecord` / `ToggleRecord` | Transmissão | Liga e desliga a gravação (`StopRecord` traz `outputPath` quando o 4clip sabe o arquivo). |
| `GetStreamStatus` / `GetRecordStatus` | Leitura | `outputActive`, `outputDuration` (ms) e `outputTimecode`; na gravação, `outputPaused: false` (o 4clip não pausa). Bytes e reconexão ficam de fora. |
| `GetInputList` | Leitura | Os canais do mixer. Com `inputKind` diferente de `fourclip_audio_channel`, lista vazia. |
| `GetInputMute` / `SetInputMute` / `ToggleInputMute` | Leitura / Áudio / Áudio | Mudo do canal. |
| `GetInputVolume` / `SetInputVolume` | Leitura / Áudio | Volume em `inputVolumeMul` ou `inputVolumeDb` (exatamente um dos dois). |

Cenas por `sceneName` ou `sceneUuid` (com os dois, vale o uuid); entradas por `inputName` ou
`inputUuid`. Respostas de erro seguem o OBS: campo faltando **300**, tipo errado **401**, texto
vazio **403**, não existe **600**, saída já ligada **500**, saída já desligada **501**, a ação
falhou no 4clip (transição em andamento, por exemplo) **702** com o motivo em `comment`.

- **Sem permissão:** o protocolo não tem um status de "proibido"; o 4clip responde **703**
  (`CannotAct`) com `comment` "Este token não tem a permissão …".
- **Volume:** `inputVolumeMul` de 0 a 20 ou `inputVolumeDb` de −100 a 26, como no OBS (fora disso:
  402; os dois juntos: 404; nenhum: 300). Dentro da faixa do OBS mas fora da do mixer do 4clip, o
  valor é limitado ao mínimo ou ao máximo do canal; `inputVolumeMul` 0 vira o mínimo.
- **`GetVersion`:** `obsVersion` é o nível de compatibilidade que o 4clip imita (`30.2.0`), não um
  OBS de verdade; `obsWebSocketVersion` `5.5.0`; `fourclipVersion` é a versão do 4clip;
  `supportedImageFormats` vem vazio (o 4clip não manda capturas por aqui; use o
  [snapshot JPEG](#snapshot-jpeg) da API HTTP). O nome do preset e do computador não existem
  no protocolo do OBS: ficam só no `hello`/`state` da API do 4clip.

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

Os níveis medidos (`InputVolumeMeters`, de alto volume) não existem no 4clip.

### Lotes (`RequestBatch`, op 8)

- `executionType` 0 (`SerialRealtime`, padrão) e 2 (`Parallel`) rodam em série, na ordem (os
  pedidos do 4clip são instantâneos, o resultado é o mesmo); 1 (`SerialFrame`) responde **206** em
  cada pedido; −1 ou outro valor fecha a conexão com 4005.
- `haltOnFailure` para no primeiro pedido que falhar.
- `Sleep` com `sleepMillis` de 0 a 50000, sem travar o 4clip e nunca mais curto que o pedido. Se a
  conexão cair no meio, o lote para e não responde.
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
