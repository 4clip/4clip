# API do Take

O Take pode ser controlado pela rede local: app de celular, Stream Deck, Bitfocus Companion,
planilhas, scripts e outros programas da igreja. São dois jeitos de falar com ele:

| | WebSocket | HTTP |
|---|---|---|
| Porta padrão | 4600 | 4601 |
| Para quê | controle em tempo real e eventos (tally, o que está no ar) | comandos simples por URL, no estilo da API do vMix |
| Endereço | `ws://IP-do-computador:4600` | `http://IP-do-computador:4601/api/v1` |

Os dois usam o mesmo **token de acesso** e executam as mesmas [funções](#funções).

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
- **Gerar novo** troca o token na hora: todos os clientes conectados pelo WebSocket são
  desconectados (código 4001) e precisam do token novo.

## WebSocket

Mensagens de texto em JSON. Toda mensagem tem `type`. Pedidos podem ter `id` (texto ou número),
que volta igual na resposta: use para casar pedido e resposta.

### 1. Apresentação (`hello`)

A primeira mensagem tem que ser um `hello` com o token, em até 5 segundos:

```json
{"type": "hello", "token": "stk_...", "client": "Stream Deck XL"}
```

`client` é o nome que aparece em "Conectados agora". Resposta:

```json
{"type": "hello", "ok": true, "server": "Take", "protocol": 1}
```

Sem `hello` a tempo, `hello` sem token, token errado ou qualquer outra mensagem antes do `hello`:
o Take fecha a conexão com o código **4001** e o motivo.

### 2. Executar uma função

```json
{"type": "function", "id": "7", "name": "Cut", "params": {"input": 2}}
```

```json
{"type": "result", "id": "7", "ok": true}
{"type": "result", "id": "8", "ok": false, "error": "Input não encontrado: 99"}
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
      {"id": 2, "number": 2, "name": "Câmera Geral", "kind": "camera", "state": "off"}
    ]
  }
}
```

- `program`, `preview` e cada item de `overlays`: o input ou `null`.
- `inputs`: na ordem da grade. `id` é estável (não muda ao reordenar); `number` é a posição na
  grade (1 = primeiro). `kind`: `camera`, `screen`, `network`, `video`, `image`, `list`,
  `slides`, `title`, `browser`, `plugin`.
- `state` de cada input é o tally: `program` (no ar, inclusive como overlay), `preview` ou `off`.
- `multiCorder`: o MultiCorder (um arquivo por input) está gravando. `replay`: o replay está
  guardando os últimos segundos do program (dá para usar `SaveReplay`).

### 4. Eventos

Depois do `hello`, o Take empurra eventos sempre que algo muda de fato:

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
| `inputs` | `{"inputs": [{"id", "number", "name", "kind"}]}`: a lista mudou (input novo, removido, renomeado, reordenado) |

Gravar, transmitir, o MultiCorder e o replay mudam quando o motor confirma, não no instante do
pedido.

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
| 4001 | sem `hello` em 5 s, token ausente ou errado, ou token trocado |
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
| 404 | `{"ok": false, "error": "Endereço não encontrado."}` | caminho desconhecido |
| 405 | `{"ok": false, "error": "Use GET ou POST."}` | outro método (PUT, DELETE...) |

O corpo do POST pode ter até **64 KB**. Acima disso a conexão é fechada sem resposta (limite do
servidor HTTP usado); mande os parâmetros na URL ou num corpo menor.

Sem cabeçalhos CORS: páginas da web de outros endereços não conseguem chamar a API pelo navegador.

## Funções

Nomes como no vMix, sem diferenciar maiúsculas (`Cut`, `cut`, `CUT`).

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

| Função | Parâmetros | O que faz |
|---|---|---|
| `Cut` | `input` (opcional) | Corte seco do preview para o program. Com `input`, ele vai ao preview antes. |
| `Fade` | `input` (opcional) | O mesmo que `QuickPlay`. |
| `QuickPlay` | `input` (opcional) | Leva o preview ao ar com a transição padrão. Com `input`, ele vai ao preview antes. |
| `Transition` | `transition` (Fade, Merge, Wipe, Stinger), `input` (opcional) | Leva o preview ao ar com a transição pedida. |
| `PreviewInput` | `input` | Põe o input no preview. |
| `CutDirect` | `input` | Põe o input direto no program, sem mexer no preview. |
| `OverlayInput1` … `OverlayInput4` | `input` (opcional; padrão: o do preview) | Liga o input no overlay; se ele já está lá, desliga. |
| `OverlayInput1In` … `OverlayInput4In` | `input` (opcional; padrão: o do preview) | Liga o input no overlay (se já está, nada muda). |
| `OverlayInput1Out` … `OverlayInput4Out` | | Desliga o overlay. |
| `OverlayInputAllOff` | | Desliga os quatro overlays. |
| `FadeToBlack` | | Liga/desliga o Fade to Black. |
| `StartRecording` | | Começa a gravar (se já grava, nada muda). Falha se a gravação não está configurada. |
| `StopRecording` | | Para a gravação, **sem pedir confirmação** ao operador. |
| `StartStreaming` | | Começa a transmitir. Falha se nenhum destino está pronto (ex.: sem chave). |
| `StopStreaming` | | Para a transmissão, **sem pedir confirmação** ao operador. |
| `StartMultiCorder` | | Começa o MultiCorder: cada input marcado em Configurações › Gravação num arquivo próprio (se já grava, nada muda). Falha sem inputs marcados ou sem pasta. |
| `StopMultiCorder` | | Para o MultiCorder, **sem pedir confirmação** ao operador. A gravação do program continua. |
| `SaveReplay` | | Grava os últimos segundos guardados pelo replay na pasta das gravações (como a tecla F9). Falha com o replay desligado ou com o replay anterior ainda sendo salvo. |
| `NextItem` | `input` (opcional; padrão: o do program) | Próximo item da Lista ou próxima página dos Slides. |
| `PreviousItem` | `input` (opcional; padrão: o do program) | Item ou página anterior. |

`StartMultiCorder` e `StopMultiCorder` têm os nomes das funções do vMix. O vMix não tem um
"salvar replay" de um passo só (lá se marca entrada e saída e se exporta), então `SaveReplay` é
do Take.

Durante uma transição automática, funções de transição e de troca de preview/program falham com
"Aguarde: uma transição está em andamento." Tente de novo depois.

## Webhooks

O caminho inverso (o Take chamando o seu sistema quando algo acontece, com corpo JSON assinado
por HMAC-SHA256) está em [WEBHOOKS.md](WEBHOOKS.md).

## Ainda não disponível

- Protocolo obs-websocket v5 (porta 4455), para apps feitos para o OBS.
- Tokens com permissões por aparelho.
- Pareamento do app mobile por QR code.
- `NextItem`/`PreviousItem` em inputs de plugin (ex.: estrofes do Meu Hinário).
