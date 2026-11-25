# Pedidos ao 4clip

Os itens pedidos para pareamento, identificação, prévias e controle do Meu Hinário estão atendidos e descritos em [`docs/API.md`](../../docs/API.md): QR com porta HTTP opcional, anúncio mDNS `_fourclip._tcp`, identidade `project`/`host`/`httpPort`/`wsPort`, evento `project`, snapshots JPEG e estado/eventos/funções do Meu Hinário.

## Busca e fila do hinário

Atendidos pela API do 4clip:

- `HymnSearch` recebe `query`, `hymnal` opcional e `limit`, exige permissão `read` e devolve resultados `{ hymnal, number, title }` sem diferenciar acentos ou maiúsculas.
- `HymnQueueRemove` recebe `index`; `HymnQueueMove` recebe `from` e `to`. As duas funções exigem permissão `inputs` e publicam o evento `hymnal` após uma alteração.

Não há pedidos pendentes desta etapa.
