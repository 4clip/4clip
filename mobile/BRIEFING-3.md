# 4clip Remoto — briefing da terceira etapa (acabamento para o primeiro aparelho)

Continua as etapas anteriores: `mobile/BRIEFING.md` e `mobile/BRIEFING-2.md` **continuam valendo
inteiros** (stack, camadas, proibições, comandos com `node -r "$NONATIVE"`, textos sem
"culto"/"templo", commits com o autor do `git config`, sem coautor e sem menção a IA). Leia os
três e o código atual de `mobile/` antes de começar. Não altere os briefings.

Objetivo: o primeiro dev client gerado no EAS tem que funcionar de primeira num iPhone e num
Android na rede da igreja. Nada aqui depende de recurso novo do 4clip.

## 1. Configuração nativa (app.json / plugins) — o mais importante

Sem isso o app nem conecta num aparelho de verdade:

- **Android, tráfego sem TLS**: o 4clip usa `ws://` e `http://` na rede local, e o Android 9+
  bloqueia tráfego sem TLS por padrão. Use `expo-build-properties` com
  `android.usesCleartextTraffic: true` (instale com `npx expo install`).
- **iOS, ATS**: `NSAppTransportSecurity` → `NSAllowsLocalNetworking: true` (conexões a IPs e
  nomes `.local`). Mantenha `NSLocalNetworkUsageDescription` e `NSBonjourServices`.
- Identificadores: `ios.bundleIdentifier` e `android.package` = `io.fourclip.remoto`.
- Android: permissões de câmera (o plugin do expo-camera já cuida) e as de rede/multicast que o
  `react-native-zeroconf` exige (`ACCESS_WIFI_STATE`, `CHANGE_WIFI_MULTICAST_STATE`); confira a
  documentação da versão instalada e se ela precisa de plugin de config.
- `react-native-zeroconf` não tem config plugin oficial: se for necessário algo nativo, escreva um
  config plugin local pequeno em `mobile/plugins/` (sem `prebuild`).
- `expo-keep-awake`, `expo-haptics`: confira se precisam de algo em `app.json`.
- Rode `npx expo-doctor` (com `node -r "$NONATIVE"` se travar) e corrija o que ele apontar; o que
  não puder corrigir, explique.
- `eas.json`: perfis `development` (dev client, distribuição interna, simulador iOS desligado),
  `preview` (interno) e `production`; `channel` em cada um para o EAS Update.

## 2. Ícone e splash

- Crie o ícone em SVG em `mobile/assets/icon.svg`: fundo escuro do tema, um símbolo simples de
  "corte" (dois retângulos de monitor, preview e program, com uma seta), sem texto.
- Gerar PNG exige ferramenta nativa (que trava aqui). Escreva um script `mobile/scripts/icons.mjs`
  que gera `icon.png` (1024), `adaptive-icon.png` e `splash.png` a partir do SVG usando
  **`@resvg/resvg-wasm`** (WebAssembly, sem `.node`). Rode e commite os PNG. Se o wasm não funcionar,
  deixe o script e explique.
- Ligue no `app.json` (`icon`, `android.adaptiveIcon`, plugin `expo-splash-screen` com a cor de
  fundo do tema).

## 3. 4clips salvos

- Na aba Conexão, cada 4clip conhecido ganha ações **Esquecer** (apaga da lista e o token do
  secure-store, com confirmação) e **Renomear** (só o apelido local).
- Testes do armazenamento (`fourclipStorage`) com secure-store falso.

## 4. Porta HTTP e endereço

- `FourclipTarget` ganha `httpPort` (padrão 4601). O `HttpSnapshotSource` usa essa porta em vez do
  4601 fixo. No modo Manual, um campo opcional "Porta HTTP" recolhido em "Avançado".
- Guarde `httpPort` junto do 4clip conhecido.

## 5. Mensagens e estados

- Revise todos os códigos de erro que o app pode receber ou gerar (pareamento, fechamento,
  `forbidden`, rede, timeout, link inválido, câmera negada, mDNS indisponível) e garanta uma
  mensagem clara em português para cada um, num só lugar (`i18n`), com teste que falha se um
  código conhecido não tiver texto.
- Câmera negada: explicar e oferecer abrir os Ajustes (`Linking.openSettings()`).
- Banner de "Reconectando…" consistente em todas as abas, sem apagar o conteúdo.

## 6. Idioma

- Mantenha `pt-BR` como padrão. Prepare `src/i18n/index.ts` que escolhe o idioma pelo aparelho
  (`expo-localization`) e crie `en.ts` com as mesmas chaves (tipagem que impede chave faltando).
  Textos de marca ("4clip", "4clip Remoto") não se traduzem.

## Entrega

- `tsc`, eslint e jest passando, com o número de testes antes/depois.
- `mobile/README.md`: passos exatos para gerar o primeiro dev client no EAS (login, `eas init`,
  `eas build --profile development --platform ios|android`, instalar, `npx expo start
  --dev-client`), sem rodar nenhum deles.
- Resposta final: o que foi feito em cada item, o que ficou de fora e por quê, e a saída resumida
  das verificações.
