# 4clip Remoto — briefing da quarta etapa (4clip falso e testes de ponta a ponta)

Continua as etapas anteriores: `BRIEFING.md`, `BRIEFING-2.md` e `BRIEFING-3.md` **continuam
valendo inteiros** (stack, camadas, proibições, `node -r "$NONATIVE"`, textos sem
"culto"/"templo", commits com o autor do `git config`, sem coautor e sem menção a IA). Leia todos
e o código atual de `mobile/`. Não altere os briefings.

Objetivo: poder desenvolver e testar o app sem o 4clip aberto, e provar o `FourclipClient` contra um
servidor WebSocket de verdade (não só o socket falso dos testes unitários).

## 1. 4clip falso (`mobile/tools/fake-fourclip/`)

Servidor Node (TypeScript ou `.mjs`, só dependências puras em JS — `ws` serve; nada com `.node`)
que imita o 4clip seguindo **exatamente** `docs/API.md`:

- WebSocket na porta 4600 (configurável por argumento): `hello` com token (5 s de prazo, 4001 se
  errado), `pair` com código de 6 dígitos impresso no console ao iniciar (5 min, uma vez, erros
  `invalid_code`/`code_expired`/`too_many_attempts`, 3 erros fecham com 4001), `ping`/`pong`,
  `state`, `function` com as funções de inputs, overlays, FTB, transições e áudio da tabela da
  API (atualizando o estado e emitindo os eventos, inclusive antes do `result`), permissões por
  token (`forbidden`), limites (4 KB antes do `hello`, 64 KB depois → 1009).
- Estado de exemplo de uma igreja: 8 inputs (câmeras, slides, vídeo, título, Hinário de plugin),
  4 transições, 6 canais de áudio com Master, buses A–E. Nome do projeto "Evento de domingo".
- Simula o `hymn.changed` a cada 20 s (estrofe seguinte) para a aba Hinário ter o que mostrar.
- HTTP na 4601: `GET /api/v1/snapshot` devolvendo um JPEG pequeno gerado em JS puro (pode ser um
  JPEG fixo embutido em base64 por cor/alvo) com Bearer, para exercitar o `HttpSnapshotSource`.
- Imprime no console o endereço IP da máquina, o token principal e o link `fourclip://pair?...` (o
  mesmo formato do QR) para testar o pareamento no celular.
- Comando: `npm run fake-fourclip` (documente no README).
- Comandos de console simples (stdin): `cut`, `drop` (derruba todas as conexões sem close, para
  testar a reconexão), `close 4001`, `revoke`, `stream on|off`.

## 2. Testes de ponta a ponta (jest)

Uma suíte que sobe o 4clip falso numa porta livre e usa o `FourclipClient` real com o `WebSocket` do
Node (ou `ws` como fábrica), cobrindo: pareamento completo e token salvo; `hello` e `state`;
`Cut`/`PreviewInput` mudando o estado pelos eventos; `forbidden` para token sem permissão;
derrubar o servidor e o cliente reconectar e pedir o estado de novo; 4001 apagar o token.
Os testes não podem deixar portas ou timers abertos (`--detectOpenHandles` limpo).

## 3. Revisão de qualidade do app inteiro

Releia `mobile/` inteiro com olhos de revisor e corrija:
- funções acima de ~20 linhas e arquivos acima de ~250 que dá para dividir sem artificialidade;
- duplicações; nomes ruins; `any`/casts desnecessários; efeitos do React com dependências erradas
  (estado que muda a cada evento do 4clip reiniciando coisas caras);
- qualquer texto visível fora do `i18n`, cor fora do tema, botão que não faz nada.
Liste no resumo o que mudou e por quê.

## Entrega

- `tsc`, eslint e jest passando, com o número de testes antes/depois.
- README atualizado (4clip falso e como testar no celular contra ele).
- Resposta final: o que foi feito, o que ficou de fora e por quê, e a saída resumida das
  verificações.
