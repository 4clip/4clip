# 4clip Remoto — briefing da segunda etapa

Continua a primeira etapa (`mobile/BRIEFING.md`, que **continua valendo inteiro**: stack, camadas,
proibições, textos sem "culto"/"templo", commits). Leia os dois antes de começar, e o código atual
de `mobile/`.

Esta etapa não depende de nada novo do 4clip. Foco: deixar o código fácil de crescer e as telas
fiéis aos mockups.

## Regras desta máquina (leia com atenção)

- **Nenhum build nativo** (lista do BRIEFING.md). Nada fora de `mobile/`.
- Um serviço do macOS está travando o carregamento de módulos nativos `.node`. Rode as ferramentas
  sempre assim, a partir de `mobile/` (o arquivo `-r` desliga só os `.node`):
  - testes: `node -r "$NONATIVE" node_modules/.bin/jest --ci --no-watchman`
  - lint: `node -r "$NONATIVE" node_modules/.bin/eslint .`
  - tipos: `node node_modules/.bin/tsc --noEmit`
  `$NONATIVE` é o caminho passado no pedido. Se algo ficar mais de 2 minutos sem saída, mate e
  relate; não repita em laço.
- **Commits**: use o autor do `git config` do repositório (não passe `-c user.name`, nem
  `--author`). Nenhuma menção a Codex, IA ou coautor no commit. Português, imperativo, pequenos.
- Não altere `BRIEFING.md` nem este arquivo.

## 1. Dividir o `FourclipClient` (src/api)

`FourclipClient.ts` tem ~470 linhas e mistura responsabilidades. Divida, **sem mudar o comportamento
público** (a API de `FourclipClient` usada pelo store continua igual, e todos os testes atuais passam
sem afrouxar nenhum):

- `RequestRegistry`: ids, pendências com timeout, casar `result`/`state` pelo `id`, rejeitar tudo.
- `Heartbeat`: ping a cada 5 s, mede o `pong`, avisa timeout (recebe relógio e timers injetáveis).
- `ReconnectPolicy`: sequência de espera (0,5 → 1 → 2 → 5 s), espera longa do 4003, zera ao conectar.
- `closeCodes.ts`: o que fazer com cada código de fechamento (tabela pura, testável).
- `FourclipClient` fica como orquestrador, de preferência abaixo de ~250 linhas. Funções de até ~20
  linhas quando der. `requestState` e `requestStateInternal` duplicados viram um só.
- Testes unitários novos para cada peça extraída.

## 2. Testes do store (`src/store/useFourclipStore.ts`)

O store não tem teste. Injete a fábrica do `FourclipClient` (ou do socket), o armazenamento e a
descoberta para poder testar sem módulos nativos, e cubra: conectar troca o cliente anterior;
erro de `result` vira aviso curto; `forbidden` vira o texto de permissão; `connectByLink` com link
inválido não conecta; 4clip conectado entra na lista de conhecidos; `hasPermission`. Mocks de
`expo-device`/`expo-secure-store` só nos testes.

## 3. Telas fiéis aos mockups

Compare cada tela com o mockup (`design/mockup/Mobile*.dc.html` — o HTML e a lógica de exemplo
do `<script>`) e ajuste layout, ordem, rótulos, estados vazios e de erro. Em especial:

- **Hinário** (`MobileHymnal`): hoje é uma tela simplificada. Monte o layout do mockup — cabeçalho
  com o hino e o progresso, quadro PROGRAM com a letra atual, chips das estrofes, barra inferior
  Anterior/Próxima, seção da fila e da busca — preenchido com o que chega pelo `hymn.changed`.
  Tudo que precisa de API que ainda não existe (pular estrofe, anterior/próxima, ocultar letra,
  fila, busca) fica **desabilitado** com o comentário `// Aguarda API do Meu Hinário` no código —
  nunca texto de código na tela. Explique ao usuário, em uma linha visível, que o controle pelo
  celular chega numa próxima versão. "FILA DO CULTO" vira "FILA DO EVENTO".
- **Inputs**, **Áudio**, **Conexão**: confira item por item com o mockup e corrija diferenças.
  O cronômetro do "AO VIVO" **não volta** (o 4clip não informa o início da transmissão): fica só o
  selo "AO VIVO".
- Arquivos de tela acima de ~250 linhas (`ConnectionScreen.tsx` tem ~390): quebre em componentes
  menores por seção (ex.: `connection/NetworkTab.tsx`, `QrTab.tsx`, `CodeTab.tsx`, `ManualTab.tsx`).

## 4. Acessibilidade e toque

- Todo controle com `accessibilityRole`, `accessibilityLabel` quando só tem ícone, e
  `accessibilityState` (`disabled`, `selected`).
- Alvos de toque ≥ 44 pt (use `hitSlop` quando o visual for menor).
- Fader: `accessibilityRole="adjustable"` com `accessibilityActions` increment/decrement (passo de
  ~2) e `accessibilityValue` em dB.

## 5. Preparar a prévia de vídeo (desligada)

O 4clip vai expor `GET http://<host>:4601/api/v1/snapshot?target=program|preview` ou
`?input=id:N`, com `w` (largura, até 640), JPEG, `Cache-Control: no-store`, token em
`Authorization: Bearer <token>`. O formato final ainda será confirmado.

- Implemente `HttpSnapshotSource` atrás da interface `SnapshotSource` que já existe, com a URL e o
  cabeçalho acima, intervalo configurável (program/preview ~3/s, miniaturas ~1 a cada 2 s), e
  **parando** quando a tela sai de foco ou o app vai para segundo plano.
- Ela começa **desligada**: liga só se `GET /api/v1/snapshot?target=program&w=16` responder 200
  `image/jpeg`; 404 ou erro → continua no bloco colorido atual, sem aviso ao usuário e sem tentar
  de novo até reconectar.
- Testes da montagem da URL, do cabeçalho e da detecção (fetch falso).

## Entrega

- `tsc`, eslint e jest passando (comandos acima), e o número de testes antes/depois.
- Atualize `mobile/README.md` (estrutura de pastas) se mudou.
- Resposta final: o que foi feito em cada item, o que ficou de fora e por quê, e a saída resumida
  das três verificações.
