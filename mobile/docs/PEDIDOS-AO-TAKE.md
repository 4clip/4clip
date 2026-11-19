# Pedidos ao Take

Esta etapa do app já fala o protocolo publicado em `docs/API.md`. Os itens abaixo ainda dependem de mudanças no Take. Formatos marcados como proposta são uma sugestão compatível com as mensagens e funções existentes.

## QR de pareamento

Na tela **Parear app mobile › Gerar código**, mostrar um QR com o link já combinado:

```text
take://pair?host=192.168.0.10&port=4600&code=482913&name=MacBook%20da%20m%C3%ADdia
```

- `host` deve ser um endereço alcançável pelo celular na rede local.
- `port` é a porta WebSocket configurada, padrão `4600`.
- `code` é o código de seis dígitos vigente, de uso único e válido por cinco minutos.
- `name` é opcional e contém o nome do computador, percent-encoded em UTF-8.
- Gerar outro código deve invalidar o anterior, conforme o comportamento atual de pareamento.

O app valida o esquema, o host, a porta e o código antes de abrir qualquer socket.

## Anúncio mDNS

Anunciar o serviço `_take._tcp` na rede local enquanto o servidor WebSocket estiver ligado.

TXT esperados:

| Chave | Valor |
| --- | --- |
| `name` | Nome do computador, por exemplo `MacBook da mídia` |
| `protocol` | Versão numérica do protocolo, atualmente `1` |

O registro SRV fornece host e porta WebSocket. O app combina anúncios atuais com os Takes pareados e salvos localmente. Uma lista vazia é válida enquanto o anúncio não existir.

## Nome do projeto e do computador

Adicionar os campos opcionais `projectName` e `computerName` à resposta de `hello` e ao objeto `state`:

```json
{
  "type": "hello",
  "ok": true,
  "server": "Take",
  "protocol": 1,
  "permissions": ["read", "inputs", "audio"],
  "projectName": "Encontro de domingo",
  "computerName": "MacBook da mídia"
}
```

No retorno de `state`, os mesmos campos ficam ao lado de `program`, `inputs`, `audio` e `transitions`:

```json
{
  "type": "state",
  "id": "12",
  "state": {
    "projectName": "Encontro de domingo",
    "computerName": "MacBook da mídia"
  }
}
```

Os campos são opcionais para manter compatibilidade com clientes existentes. O app usa o nome do QR/mDNS e, na ausência dele, o host/IP digitado.

## Snapshot JPEG

O protocolo atual não envia imagens de preview. A interface `SnapshotSource` do app fica vazia até existir um endpoint real; não há chamadas de snapshot nesta etapa.

Proposta para o endpoint HTTP na porta `4601`:

```http
GET /api/v1/snapshot?input=id:4 HTTP/1.1
Host: 192.168.0.10:4601
Authorization: Bearer stk_…
```

- `input` aceita a referência estável `id:N` definida pela API.
- Resposta `200` com `Content-Type: image/jpeg` e o quadro mais recente.
- Token inválido ou sem permissão retorna `401` ou `403`, de acordo com o padrão HTTP do Take.
- Input sem quadro disponível retorna `404`; o endpoint não deve bloquear a thread de controle WebSocket.

O formato de autorização e o limite de frequência devem seguir a implementação atual da API HTTP antes de o endpoint ser ativado no app.

## Controles do Meu Hinário

O Take publica `hymn.changed` com `presentation`, `hymnal`, `number`, `title`, `stanza`, `stanzas`, `chorus` e `text`. O app já renderiza esse evento. A API ainda não tem ações para mudar estrofes, ocultar letra, fila ou busca; esses controles aparecem desabilitados.

Proposta de funções WebSocket, usando o formato existente `function`/`result` e a referência estável do input Hinário:

| Função proposta | Parâmetros | Resultado |
| --- | --- | --- |
| `HymnNextStanza` | `input` opcional | Avança uma estrofe ou refrão |
| `HymnPreviousStanza` | `input` opcional | Volta uma estrofe ou refrão |
| `HymnSetStanza` | `input`, `value` (posição) | Vai para uma estrofe/refrão específico |
| `HymnSetVisibility` | `input`, `value` (`true`/`false`) | Mostra ou oculta a letra sem trocar o fundo |
| `HymnQueueAdd` | `input`, `number` | Adiciona um hino à fila |
| `HymnQueueRemove` | `input`, `number` | Remove um hino da fila |
| `HymnQueueMove` | `input`, `from`, `to` | Reordena a fila |
| `HymnQueueLoad` | `input`, `number` | Carrega o hino da fila |
| `HymnSearch` | `input`, `query` | Busca por número ou título |

Cada chamada deve exigir uma permissão explícita, validar o input/plugin ativo e responder com `result` casado pelo mesmo `id`. Sugestão para os resultados de busca: evento `hymn.search_results` com `presentation`, `query` e `results` (cada resultado com `hymnal`, `number` e `title`). Os nomes são propostas até serem confirmados pelo Take.
