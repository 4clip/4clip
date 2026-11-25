# 4clip Remoto — briefing da quinta etapa (integrar a API nova do 4clip)

Continua as etapas anteriores: `BRIEFING.md` a `BRIEFING-4.md` **continuam valendo** (stack,
camadas, proibições, textos sem "culto"/"templo", commits com o autor do `git config`, sem coautor
e sem menção a IA). Não altere os briefings.

O 4clip agora expõe o que o app pedia. **A fonte da verdade é `docs/API.md`** (já neste branch):
leia inteiras as seções "Parear o app mobile" (com "O QR code"), "Achar o 4clip na rede (mDNS)",
"1. Apresentação (hello)", "3. Pedir o estado", "4. Eventos", "Snapshot JPEG" e "Hinário (Meu
Hinário)" + "Ações de plugins". Onde este briefing e a API divergirem, vale a API.

Ferramentas: o problema do macOS que travava módulos nativos foi resolvido. Rode normalmente
(`npx jest --ci`, `npx eslint .`, `npx tsc --noEmit`); se algo travar mais de 2 minutos, use
`node -r "$NONATIVE" ...` como antes.

## 1. QR

`fourclip://pair?host=&port=&code=&name=&http=`. `http` (porta HTTP) é opcional e só vem com a API
HTTP aberta; `name` é UTF-8 URL-encoded e pode faltar. Ajuste o parser e os testes; guarde
`httpPort` no 4clip conhecido. Sem `http`, o app trata a prévia como indisponível (não chuta 4601
para 4clips vindos do QR).

## 2. mDNS

Serviço `_fourclip._tcp`, porta = WebSocket, nome da instância = nome do computador, TXT `name`,
`protocol`, `version`, `http` (só com HTTP ligado). Leia o TXT no `react-native-zeroconf`, ignore
`protocol` diferente de `1` (mostrando "versão incompatível"), guarde `httpPort`. Testes do mapeamento
TXT → 4clip descoberto.

## 3. Identidade no hello e no state

Campos `project`, `host`, `httpPort` (null se desligado) e `wsPort`. **Troque `projectName` e
`computerName` por `project` e `host`** em todo o app (protocolo, reducer, store, telas, testes) e no
4clip falso. No hello eles só vêm para tokens com Leitura. Evento `project` (`{"project": "…"}`) ao
abrir preset ou renomear. `httpPort` do hello/state tem prioridade sobre o salvo e atualiza o 4clip
conhecido. Topo das telas: nome do projeto e do computador.

## 4. Snapshot

Ajuste o `HttpSnapshotSource` ao formato final: porta `httpPort`; `w` só 160/320/480/640 (peça 320
para miniaturas — é o tamanho nativo — e 480 para program/preview); Bearer.
- Detecção: em vez do `w=16`, use `target=program&w=160`.
- `503` com `Retry-After`: respeite o tempo (1 s = ainda sem quadro, continua tentando;
  `code: "not_available"` com 30 s = motor sem imagens, desliga as prévias até reconectar).
- `404` numa miniatura: para só aquela; `401/403`: desliga as prévias e loga.
- `httpPort: null` → prévias desligadas.
Testes para cada resposta.

## 5. Hinário

- `state.hymnal` (`{presentation,input,hymnal,number,title,stanza,stanzas,chorus,end,text,lines,
  hidden,queue:[{hymnal,number,title,current}]}`) e evento `hymnal` (mesmo objeto ou `null`)
  passam a ser a fonte da aba Hinário; `hymn.changed` fica como complemento (ganhou `lines`).
- **`text` é só a primeira linha; a estrofe inteira está em `lines`.** O refrão **não conta** em
  `stanza`/`stanzas`.
- Ligue os controles que estavam desabilitados, com a permissão `inputs`: anterior/próxima
  (`HymnPrevious`/`HymnNext`), pular para estrofe ou refrão (`HymnStanza` com `value=N|chorus`),
  ocultar/mostrar letra (`HymnHide`/`HymnShow`, conforme `hidden`), abrir hino por número
  (`HymnOpen` com `number`), fila (`HymnQueueAdd`, `HymnQueueNext`, `HymnQueuePrevious`) e a lista
  da fila de `queue`. Sem `input` nas chamadas (o 4clip usa `state.hymnal.input`).
- `{"ok":false,"code":"not_available"}` → mensagem "O plugin Meu Hinário está desativado no 4clip".
- Busca por título: a API não tem catálogo; a busca fica só por **número** (diga isso na tela).
- Tire os comentários `// Aguarda API do Meu Hinário` do que foi ligado.

## 6. 4clip falso

Atualize `tools/fake-fourclip` para o formato final: QR com `http`, `project`/`host`/`httpPort`/`wsPort`
no hello e no state, evento `project`, snapshot com as larguras e respostas acima,
`state.hymnal` + evento `hymnal` + `lines`, **refrão fora da contagem**, e as funções `Hymn*`
(e `not_available` com uma opção `--no-hymnal`). Ele continua sendo a referência executável da
API: confira cada resposta com `docs/API.md`. Os testes de ponta a ponta cobrem o hinário e o
snapshot novos.

## Entrega

- `tsc`, eslint e jest passando, com o número de testes antes/depois.
- `mobile/docs/PEDIDOS-AO-4CLIP.md`: marque o que foi atendido; deixe só o que ainda faltar.
- README atualizado.
- Resposta final: o que foi feito em cada item, o que ficou de fora e por quê, e a saída resumida
  das verificações.
