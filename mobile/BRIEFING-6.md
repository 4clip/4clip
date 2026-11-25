# 4clip Remoto — briefing da sexta etapa (busca e fila do hinário)

Continua as etapas anteriores: `BRIEFING.md` a `BRIEFING-5.md` **continuam valendo** (stack,
camadas, proibições, textos sem "culto"/"templo", commits com o autor do `git config`, sem coautor
e sem menção a IA). Não altere os briefings. Ferramentas rodam normalmente (`npx jest --ci`,
`npx eslint .`, `npx tsc --noEmit`).

O 4clip ganhou três funções do Meu Hinário. Fonte da verdade: `docs/API.md` (tabela e texto do
"Hinário (Meu Hinário)", incluindo `HymnSearch`) e `docs/plugins/MEU-HINARIO.md`. Leia antes.

## 1. Resultado de função com dados

Hoje `FourclipClient.call` devolve só `{ok, code, error}`. O `result` do `HymnSearch` traz `results`
ao lado de `ok`. Faça `call` devolver também os campos extras do `result` (tipado: o resultado
genérico continua igual; uma função `searchHymns(query, {hymnal, limit})` no store/cliente devolve
`{hymnal, number, title}[]`). Testes no `FourclipClient`/`RequestRegistry`.

## 2. Busca de hino (aba Hinário)

- Campo "Buscar hino" passa a buscar por **trecho do título ou número** com `HymnSearch` (permissão
  `read`), com espera de ~300 ms depois da última tecla, cancelando respostas velhas (só vale a da
  busca mais recente), `limit` 20.
- Lista de resultados: número, título e hinário. Em cada um: **Abrir** (`HymnOpen` com `number` e
  `hymnal`) e **Pôr na fila** (`HymnQueueAdd` com `number` e `hymnal`), ambos com permissão `inputs`.
- Sem resultado: "Nenhum hino encontrado com “…”." Plugin desligado (`not_available`): a mensagem que
  já existe. Tire o aviso "a busca é só por número".

## 3. Fila editável

- Cada item da fila (menos o hino aberto, `current: true`) ganha **Tirar da fila**
  (`HymnQueueRemove` com `index`, posição 0-based na ordem de `state.hymnal.queue`) e **Subir** /
  **Descer** (`HymnQueueMove` com `from`/`to`). Não precisa arrastar nesta etapa.
- Tirar da fila pede confirmação curta. Botões sem sentido ficam desabilitados (subir no primeiro,
  descer no último, nada no hino aberto).
- A fila na tela vem sempre do evento `hymnal` (não altere a lista localmente antes da resposta).
- Acessibilidade: rótulos com o título do hino ("Subir Conversão na fila").

## 4. 4clip falso

`tools/fake-fourclip`: `HymnSearch` (catálogo pequeno de exemplo, busca sem acento e sem maiúscula,
por trecho do título ou número, `limit`, mensagens de erro iguais às da API), `HymnQueueRemove` e
`HymnQueueMove` com as recusas exatas da API e o evento `hymnal` depois de cada uma. Testes de
ponta a ponta cobrindo busca, abrir, pôr na fila, tirar e mover.

## Entrega

- `tsc`, eslint e jest passando, com o número de testes antes/depois.
- `mobile/docs/PEDIDOS-AO-4CLIP.md` e README atualizados.
- Resposta final: o que foi feito, o que ficou de fora e por quê, e a saída resumida das verificações.
