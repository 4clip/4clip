# Webhooks do 4clip

O 4clip avisa outros sistemas quando algo acontece (transmissão começou, câmera entrou no ar,
preset salvo) enviando um pedido HTTP com JSON para o endereço que você cadastrar em
**Configurações › Webhooks**. Para comandar o 4clip (o caminho inverso), veja [API.md](API.md).

- Os webhooks valem para o **computador**, não para o preset: ficam nas configurações do app.
- O segredo de assinatura e os valores dos cabeçalhos extras ficam no cofre do sistema
  (Keychain no macOS), nunca nas configurações, no preset ou no histórico.
- Enviar nunca trava o vídeo: tudo é assíncrono. O segredo é lido do cofre uma vez, ao abrir o
  4clip (ou ao criar o webhook), e fica na memória: o envio não espera o Keychain.
- **Tokens vão em cabeçalho extra, não na URL.** A URL fica em texto nas configurações. Usuário e
  senha na URL (`https://usuario:senha@…`) são recusados: use um cabeçalho extra `Authorization`.
  Se o seu serviço exige o token na query (`?token=…`), funciona, mas a query fica nas
  configurações; no histórico ela aparece mascarada (`?••••••••`).

## O pedido

```
POST https://painel.exemplo/api/eventos
Content-Type: application/json
User-Agent: 4clip/1.4.2
X-4clip-Event: input.program
X-4clip-Delivery: dlv_9f31a2c4e7b0
X-4clip-Signature: sha256=3f6c…(64 caracteres hexadecimais)
Authorization: Bearer …            (cabeçalhos extras que você cadastrou)
```

O método é `POST` ou `PUT` (escolha no cadastro). O corpo:

```json
{
  "id": "dlv_9f31a2c4e7b0",
  "event": "input.program",
  "timestamp": "2026-11-15T10:42:18-03:00",
  "project": "Evento de domingo",
  "fourclip_version": "1.4.2",
  "data": {
    "input": { "id": 4, "number": 1, "name": "Câmera Púlpito", "type": "camera" },
    "previous": { "id": 7, "number": 2, "name": "Câmera Geral", "type": "camera" },
    "transition": "fade",
    "transition_name": "Fade",
    "duration_ms": 500
  }
}
```

| Campo | O que é |
|---|---|
| `id` | Identificador da entrega (o mesmo do cabeçalho `X-4clip-Delivery`). Use para ignorar repetidas. |
| `event` | Nome técnico do evento (tabela abaixo). |
| `timestamp` | Quando o evento aconteceu, ISO 8601 com o fuso do computador. |
| `project` | Nome do preset aberto. |
| `fourclip_version` | Versão do 4clip. |
| `data` | Os dados do evento. |

`input` (e `previous`) é sempre `{id, number, name, type}`: `id` é estável no preset, `number` é a
posição na grade (muda ao reordenar) e `type` é o tipo (`camera`, `screen`, `stream`, `image`, `video`,
`list`, `slides`, `title`, `plugin`…). Pode ser `null` quando não há input.

## Eventos

| Evento | Quando | `data` |
|---|---|---|
| `stream.started` | A transmissão começou (o motor confirmou). | `destinations` (nomes), `watch_url` (endereço público do vídeo, ou `null`), `bitrate_kbps`, `resolution`, `fps` |
| `stream.stopped` | A transmissão terminou. | `duration_s` |
| `stream.reconnecting` | Um destino parou de enviar depois de ter enviado (uma vez por queda). | `stalled_destinations` (quantos), `attempt` (quedas nesta transmissão) |
| `recording.started` | A gravação começou. | `file`, `format` |
| `recording.stopped` | A gravação terminou. | `file`, `duration_s`, `size_mb` (do primeiro arquivo, se existir) |
| `recording.uploaded` | Um arquivo de gravação chegou à nuvem e foi conferido (program, ISO do MultiCorder ou replay salvo, conforme as regras de envio). | `file`, `kind` (`program`, `iso`, `replay`), `preset`, `size_bytes`, `size_mb`, `provider` (`s3`, `drive`); no S3 `bucket` e `key`; no Drive `folder`, `file_id` e `link` |
| `recording.upload_failed` | O envio de um arquivo desistiu (credencial recusada, arquivo sumiu, tentativas automáticas esgotadas). "Tentar de novo" na fila envia outra vez. | `file`, `kind`, `preset`, `size_bytes`, `size_mb`, `provider`, `error` (no idioma do 4clip) |
| `input.program` | Um input foi para o program (Cut, transição, atalho, API). | `input`, `previous`, `transition` (o tipo: `cut`, `fade`, `merge`, `wipe`, `stinger`), `transition_name` (o nome do botão de transição, como no painel e na API: `Fade`, `Stinger 2`...; `Cut` no corte; o tipo quando veio da transição própria do input), `duration_ms` (a duração configurada: 0 no Cut; na T-bar o tempo real foi a mão do operador; no Stinger, o real vem do vídeo) |
| `input.preview` | Um input foi para o preview. | `input` |
| `input.added` | Um input foi criado. | `input` |
| `input.removed` | Um input foi apagado. | `input` (como era) |
| `input.signal_lost` | Um input Stream (SRT, RTMP, HLS...) que estava recebendo parou de receber sinal (nem quadro de imagem nem bloco de som) por 3 segundos. Um input que nunca conectou não "cai". | `input`, `protocol` (`srt`, `rtmp`, `hls`...), `reconnecting` (true: o 4clip tenta voltar sozinho, no intervalo escolhido no input; false: parou de tentar, só com "Reconectar") |
| `input.signal_failed` | Um input Stream não tem como receber: a porta em que ele espera o sinal (SRT listener, `udp://@`, `rist://@`) está em uso por outro programa (`port_in_use`; conferida duas vezes, 2 s entre elas, para não acusar a porta que o próprio input ainda está soltando ao "Reconectar"), ou o endereço de "Escutar em" do SRT listener não está em nenhuma rede deste computador (`address_missing`: preset de outro computador, Wi-Fi que trocou de IP). Uma vez por falha: "Reconectar" ou refazer a fonte com a falha ainda lá não gera outro; só uma falha depois de o input voltar a receber. O 4clip confere de novo a cada 2 s e, quando a porta solta ou a rede de "Escutar em" volta, o input volta a esperar sem outro evento (não é `input.signal_restored`: o sinal ainda não tinha chegado). | `input`, `reason` (`port_in_use` ou `address_missing`; o mesmo da API), `port`, `address` (só quando o listener escuta numa interface só) |
| `input.signal_restored` | O mesmo input voltou a receber depois de cair (inclusive depois de "Reconectar"). Conectar a primeira vez não conta. | `input`, `downtime_s` (segundos sem sinal) |
| `overlay.on` | Um overlay (1 a 4) entrou. | `overlay` (1–4), `input` |
| `overlay.off` | Um overlay saiu. | `overlay`, `input` (o que saiu) |
| `hymn.changed` | O hinário trocou de hino ou de estrofe (plugin Meu Hinário ativo). Andar telas dentro da mesma estrofe, parar e mostrar de novo não contam; abrir o preset também não. Cada apresentação publica o seu (telão e retorno ligados a apresentações diferentes). | `presentation` (`main` = a de todos os inputs Hinário; outra quando o input foi ligado a outra), `hymnal`, `number`, `title`, `stanza` (1 = primeira estrofe; no refrão, a da estrofe de antes), `stanzas` (sem contar o refrão), `chorus` (true no refrão), `text` (primeira linha da estrofe; no refrão, a do refrão), `lines` (a estrofe inteira, linhas separadas por `\n`) |
| `bible.changed` | A Bíblia mostrou outra passagem ou outro versículo (plugin Bíblia ativo). Andar as partes de um versículo dividido, ocultar, mostrar de novo e abrir o preset não contam. | `version` (sigla da versão), `reference` (o versículo, sem a versão: `João 3:16`; combinado: `4 Macabeus 8:28–29`), `book` (código USFM, ex.: `JHN`), `chapter`, `verse` (o primeiro número), `text` (o versículo inteiro, sem o número) |
| `scoreboard.changed` | O placar mudou (plugin Placar ativo): pontos, período ou times, e também ao zerar e ao desfazer. O relógio correndo, iniciar ou pausar e abrir o preset não contam. Fica no grupo **Inputs** da tela de cadastro. | `home`, `away` (as siglas dos times), `homePoints`, `awayPoints`, `period` (nome do período no idioma do 4clip, ex.: `2º tempo`), `change` (`points`, `period`, `teams`, `reset` ou `undo`) |
| `preset.loaded` | Um preset (.4clip) foi aberto. | `preset`, `path`, `inputs` (quantidade) |
| `preset.saved` | O preset foi salvo. | `preset`, `path`, `autosave` (true no salvamento automático) |
| `app.started` | O 4clip terminou de abrir. | `version`, `machine` (nome do computador) |
| `performance.warning` | CPU em 90% ou mais, ou quadros perdidos no render, por 3 s seguidos. Depois de avisar, só avisa de novo após 1 min estável. | `cpu_percent`, `gpu_percent` (`null` quando o motor não mede a GPU, como o libobs hoje), `fps`, `render_ms`, `lagged_frames` |

`recording.started`/`recording.stopped` falam só da gravação do program. O MultiCorder (um
arquivo por input) e o replay salvo não geram esses dois: quem precisa deles acompanha pela API
(eventos `multiCorder` e `replay`). Já `recording.uploaded` e `recording.upload_failed` saem para
os três quando o arquivo vai para a nuvem (`kind` diz qual).

### `watch_url` em `stream.started`

O 4clip transmite por RTMP com chave e não descobre sozinho onde o vídeo aparece. O endereço vem
do campo **Endereço público da transmissão** de cada destino, em **Configurações › Transmissão**
(opcional; só `http://` ou `https://`; fica no preset com as outras configurações do destino).

- `watch_url` é o endereço do **primeiro destino ligado** que tem um, na ordem da tela.
- Nenhum destino ligado com endereço: `watch_url` vem `null` (a chave sempre existe). Use então
  um endereço fixo do canal no seu sistema.

```json
"data": {
  "destinations": ["YouTube"],
  "watch_url": "https://www.youtube.com/watch?v=VIDEO_ID",
  "bitrate_kbps": 6000,
  "resolution": "1920x1080",
  "fps": 30
}
```

### Eventos de plugins

Os eventos do grupo **Igreja** (e o `scoreboard.changed`, no grupo **Inputs**) vêm de plugins
(Configurações › Plugins): cada plugin declara os que publica, com rótulo, quando e exemplo, e a
tela de cadastro mostra os dos plugins ativos.

- Plugin desativado: os eventos dele não saem. Na tela de cadastro, `hymn.changed`,
  `bible.changed` e `scoreboard.changed` aparecem desligados com o motivo "Nenhum plugin ativo
  publica".
- Um webhook que já assinava o evento **continua salvo** com ele: a lista mostra o evento como
  "indisponível" e o cadastro (rótulo "Evento de plugin", com o nome técnico embaixo) deixa
  desmarcá-lo. Webhook novo não pode assinar um evento que
  nenhum plugin ativo publica. Ao reativar o plugin, os avisos voltam a sair.
- Um plugin não publica um evento com nome do 4clip (`stream.started`…): é ignorado.

Fora do catálogo (chegam mesmo sem assinar):

| Evento | Quando | `data` |
|---|---|---|
| `test` | Botão **Enviar teste**. | `message`, `webhook` (exemplo) |
| `trigger.fired` | Gatilho **Enviar webhook** de um input (painel de propriedades › Gatilhos). | `input`, `when` (`onAir` ou `offAir`) |

Abrir um preset gera só `preset.loaded`: os inputs, o program e os overlays que mudam junto não
viram `input.added` nem `input.program`. Renomear um input também não é evento. Ao abrir o 4clip,
`app.started` sai antes do `preset.loaded` do preset de início (o `project` do `app.started` vem
vazio: nenhum preset estava aberto ainda).

Diferenças do desenho da tela, por falta do dado no motor: `stream.stopped` não traz `reason`
(o motor não diz se parou pelo operador ou por erro) e `stream.reconnecting` traz quantos destinos
pararam (`stalled_destinations`) em vez de `destination` e `max_attempts` (o motor só informa a
contagem, e o número de tentativas de reconexão é dele). Chegam quando o motor informar.

## Conferir a assinatura

`X-4clip-Signature` é `sha256=` seguido do HMAC-SHA256, em hexadecimal minúsculo, **do corpo exato
recebido** (os bytes, antes de qualquer parse de JSON), usando o segredo (`whsec_…`) mostrado no
cadastro. Compare em tempo constante e recuse se não bater.

### Node.js (Express)

```js
const crypto = require("crypto");
const express = require("express");

const SECRET = process.env.FOURCLIP_WEBHOOK_SECRET; // whsec_…
const app = express();

// raw: o HMAC é do corpo exato, não do JSON reescrito.
app.post("/fourclip", express.raw({ type: "application/json" }), (req, res) => {
  const expected = Buffer.from(
    "sha256=" + crypto.createHmac("sha256", SECRET).update(req.body).digest("hex"));
  const received = Buffer.from(req.get("X-4clip-Signature") || "");
  // Tamanho em bytes (não em caracteres): timingSafeEqual lança erro com tamanhos diferentes.
  const ok = received.length === expected.length && crypto.timingSafeEqual(received, expected);
  if (!ok) return res.status(401).end();

  const delivery = JSON.parse(req.body);
  console.log(delivery.event, delivery.data);
  res.status(204).end();
});

app.listen(8080);
```

### Python (Flask)

```python
import hashlib, hmac, os
from flask import Flask, abort, request

SECRET = os.environ["FOURCLIP_WEBHOOK_SECRET"].encode()  # whsec_…
app = Flask(__name__)

@app.post("/fourclip")
def fourclip():
    body = request.get_data()  # bytes exatos
    expected = "sha256=" + hmac.new(SECRET, body, hashlib.sha256).hexdigest()
    # bytes: compare_digest com texto fora do ASCII lança erro (500 em vez de 401).
    received = request.headers.get("X-4clip-Signature", "").encode("latin-1", "replace")
    if not hmac.compare_digest(expected.encode(), received):
        abort(401)
    delivery = request.get_json()
    print(delivery["event"], delivery["data"])
    return "", 204
```

Para evitar repetição (alguém reenviando um pedido capturado), guarde os `id` já processados e
ignore os repetidos, respondendo 2xx. Guarde por pelo menos 7 dias: o **Reenviar** do 4clip manda
o mesmo corpo, com o `id` e o `timestamp` originais, e pode ser de uma entrega de até 7 dias
atrás. Por isso não recuse pelo `timestamp` antigo; se quiser uma janela de tempo, use-a só como
segunda defesa e com pelo menos 7 dias, ou um reenvio legítimo vira falha (e conta para a pausa
automática).

## Entrega, tentativas e pausa

- **Sucesso** é qualquer resposta 2xx. Outra resposta, falta de conexão ou tempo esgotado é falha.
- **Tempo limite por envio:** 2, 5 (padrão) ou 10 segundos.
- **Tentativas:** 1, 3 (padrão) ou 5 por entrega. Intervalo **crescente** (10 s, 30 s, 90 s) ou
  **fixo** (10 s).
- **Ordem:** um envio por vez por webhook. Enquanto uma entrega espera a próxima tentativa, as
  seguintes continuam saindo.
- **Fila:** até 100 entregas esperando por webhook, somando as que estão na fila e as que esperam
  nova tentativa; acima disso a mais antiga é descartada (e aparece como descartada no histórico).
- **Pausa automática** (ligada por padrão): depois de 3 entregas seguidas que falharam todas as
  tentativas, o webhook pausa sozinho e a tela avisa. Reative quando o servidor estiver pronto.
  Testes não contam. Pausar descarta o que estava na fila.
- **Redirecionamento:** não é seguido. Um 3xx conta como falha e o histórico mostra para onde o
  servidor mandou: atualize a URL do webhook. Num 301/302/303 o pedido seria repetido como GET
  sem corpo (o evento não chegaria, mas o 200 do destino pareceria entrega), e um 3xx para
  outro servidor levaria o corpo assinado embora.
- **Resposta:** o 4clip guarda só os primeiros 2 KB da resposta.

## Modo treino (tour do primeiro evento)

Enquanto o tour do primeiro evento roda (Configurações › Geral › "Fazer o tour do primeiro
evento"), o 4clip está num preset de treino que não vai ao ar: **nenhum evento é enviado**,
nem os gatilhos dos inputs. Os eventos desse período não ficam guardados para depois. O
"Enviar teste" continua funcionando. Ao sair do tour, o 4clip volta ao preset de antes sem
`preset.loaded` (não é um preset novo) e os eventos voltam a sair. Abrir um preset no meio do
tour encerra o treino antes: o `preset.loaded` dele é enviado.

## Histórico, teste e reenvio

- O 4clip guarda as **últimas 50 entregas de cada webhook, por 7 dias**: evento, horário, código,
  duração, tentativas, cabeçalhos enviados (assinatura e valores dos extras mascarados), corpo e
  resposta. Fica em um arquivo JSON na pasta de dados do app (`webhooks/deliveries.json`). A
  URL aparece sem usuário e senha e com a query mascarada. Apagar o webhook apaga o histórico
  dele, inclusive o de um envio que ainda estava em andamento.
  Entregas que estavam na fila quando o 4clip fechou não são reenviadas ao abrir.
- **Enviar teste** manda o evento `test` uma vez, sem novas tentativas, mesmo com o webhook
  pausado. No diálogo de cadastro dá para testar antes de criar (esse teste não fica no histórico).
- **Reenviar** manda de novo **o mesmo corpo** (mesmo `id` e `timestamp` de quando aconteceu,
  mesmo `X-4clip-Delivery`), assinado com o segredo atual, como uma entrega nova no histórico.
  Use o `id` para não processar duas vezes. Webhook pausado não reenvia, e uma entrega que
  ainda está na fila ou esperando nova tentativa também não (ela ainda vai sair).
- **Gerar novo** (segredo, no diálogo Editar) prepara um segredo novo, que só passa a valer ao
  clicar **Salvar alterações**: copie, atualize o servidor e salve. Cancelar mantém o segredo
  atual.
