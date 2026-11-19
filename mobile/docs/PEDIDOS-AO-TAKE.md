# Pedidos ao Take

Os itens pedidos nas etapas anteriores para pareamento e identificação foram atendidos e estão descritos em [`docs/API.md`](../../docs/API.md): QR com porta HTTP opcional, anúncio mDNS `_take._tcp`, identidade `project`/`host`/`httpPort`/`wsPort`, evento `project`, snapshots JPEG e estado/eventos/funções do Meu Hinário.

## Busca de hino por título

A API permite abrir ou enfileirar um hino pelo número, se ele estiver disponível no Meu Hinário deste computador. Ela ainda não oferece catálogo ou busca por título. Para adicionar essa capacidade, o Take precisaria publicar uma função de consulta com `query` e devolver resultados `{ hymnal, number, title }`. Enquanto isso, o app informa que a busca fica limitada ao número.

## Remover ou reordenar hinos da fila

A API atual permite adicionar hinos e avançar ou voltar na fila, mas não remover nem reordenar itens. Uma extensão compatível pode expor `HymnQueueRemove` com `number` e `hymnal`, e `HymnQueueMove` com `from` e `to`, mantendo a permissão `inputs` e emitindo o evento `hymnal` após cada alteração.
