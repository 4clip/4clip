# 4clip Remoto

App iOS e Android para controlar o 4clip pela rede local durante eventos ao vivo. Inclui conexão por mDNS, QR, código ou token; estado em tempo real; controle de inputs e mixer; prévias JPEG; e controle do Meu Hinário com busca por título ou número, estrofes e fila editável.

O app usa Expo SDK 58, React Native, TypeScript strict, Expo Router e Zustand. O módulo mDNS é nativo, portanto o app roda em um **development client**, não no Expo Go.

## Rodar

Execute os comandos abaixo a partir desta pasta (`mobile/`).

```sh
npm install
```

### Rodar no simulador do iOS (local)

Precisa do Xcode com o runtime do iOS (Xcode › Settings › Components, ou
`xcodebuild -downloadPlatform iOS`) e do CocoaPods.

```sh
npx expo run:ios
```

O primeiro build gera a pasta `ios/` (fora do Git), instala os pods e compila; leva alguns
minutos. Depois, `npm start` e o JavaScript recarrega na hora; só é preciso rodar `npx expo run:ios`
de novo quando entrar um módulo nativo. Para o Android, `npx expo run:android` com um emulador
aberto. Nesta máquina, rode builds nativos um de cada vez, nunca em paralelo com o build do 4clip.

Sem um 4clip aberto, use o `npm run fake-fourclip` e conecte em **Conexão › Código** com
`127.0.0.1` (o simulador usa a rede do Mac).

### Criar o development client na nuvem (aparelho físico)

Para instalar num iPhone ou Android sem cabo, gere o development client no EAS Build.

1. Entre em uma conta Expo e instale o EAS CLI, se necessário:

   ```sh
   npx eas-cli@latest login
   ```

2. Vincule este projeto à conta Expo. Na primeira configuração, escolha ou crie o projeto EAS:

   ```sh
   npx eas-cli@latest init
   ```

3. Habilite as atualizações EAS. Esse comando grava o ID do projeto, a URL e a versão de runtime no `app.json`:

   ```sh
   npx eas-cli@latest update:configure
   ```

   Os perfis já usam os canais `development`, `preview` e `production` definidos em [eas.json](./eas.json).

4. Gere o development client na nuvem, escolhendo a plataforma:

   ```sh
   npx eas-cli@latest build --profile development --platform ios
   npx eas-cli@latest build --profile development --platform android
   ```

5. Abra no aparelho o link de instalação fornecido pelo EAS. Depois, inicie o servidor JavaScript:

   ```sh
   npx expo start --dev-client
   ```

O perfil `development` do [eas.json](./eas.json) inclui `expo-dev-client`, distribuição interna e build iOS para aparelho físico. Os artefatos iOS e Android precisam ser gerados separadamente. O perfil `development` usa o canal próprio, embora o dev client possa carregar bundles locais.

## Testes e qualidade

```sh
npx tsc --noEmit
npx eslint .
npx jest
```

Os testes unitários do cliente WebSocket e do store usam sockets falsos. A suíte ponta a ponta inicia o 4clip falso numa porta local livre e usa `ws` com o `FourclipClient` real; ela verifica pareamento, identidade, permissões, mudanças de estado, reconexão, fechamento 4001, busca do hinário por título/número, abertura e inclusão de hinos, e remoção e reordenação da fila. A suíte da prévia cobre JPEG, `Retry-After`, `not_available`, `404` por miniatura e erros de autorização. `--detectOpenHandles` confirma que os testes fecham conexões e timers.

As mesmas checagens (e o `npx expo-doctor`) rodam no GitHub pelo workflow `mobile`, sempre que
algo em `mobile/` muda.

### Contra um 4clip de verdade

`src/__tests__/RealFourclip.manual.test.ts` usa o `FourclipClient` real contra um 4clip aberto (pareamento,
preview e cut, overlay, volume, permissão negada, hinário e prévia JPEG). Fica pulado sem as
variáveis. No 4clip, ligue o WebSocket e a API HTTP e toque em **Gerar código**; depois:

```sh
FOURCLIP_REAL_HOST=127.0.0.1 FOURCLIP_REAL_CODE=123456 npx jest RealFourclip
```

O roteiro para conferir no aparelho está em [docs/TESTE-NO-CELULAR.md](docs/TESTE-NO-CELULAR.md).

### 4clip falso e teste no celular

Inicie o simulador de servidor dentro de `mobile/`:

```sh
npm run fake-fourclip
```

Ele abre WebSocket na porta 4600 e HTTP na 4601. O terminal mostra o IP da máquina, o token
principal, um token somente leitura, o código de pareamento (válido por 5 minutos) e o link
`fourclip://pair` com a porta HTTP. O primeiro pedido de cada alvo de snapshot responde `503` com
`Retry-After: 1`; os próximos entregam JPEG. O código só pode ser usado uma vez. Para testar num aparelho, conecte-o à mesma
rede Wi-Fi do computador, abra **Conexão › Código**, informe o IP mostrado e a porta 4600, e digite
o código. Para conexão manual, use o token principal; o token somente leitura permite confirmar
que os controles sem permissão ficam bloqueados. O servidor também entrega um JPEG pequeno no
endpoint de snapshot para a prévia HTTP.

Comandos de teclado do 4clip falso: `cut` troca o preview pelo program, `drop` derruba os sockets
sem aviso para exercitar reconexão, `close 4001` fecha clientes autenticados, `revoke` revoga os
tokens e fecha com 4001, `stream on` / `stream off` altera a transmissão e `project <nome>` troca
o nome do evento e emite `project`. Para portas alternativas, use `npm run fake-fourclip -- --port 4602 --http-port 4603`. `--pair-code 123456` fixa o código; `--pairing-fails` simula falha ao criar o token; `--no-hymnal` desativa o plugin e `--no-snapshots` simula o motor sem imagens (`503` com `Retry-After: 30`). O catálogo de exemplo cobre busca sem acentos e sem diferenciar maiúsculas, além das funções de abrir, pôr na fila, tirar e reordenar hinos.

Para regenerar o ícone, ícone adaptativo e splash a partir do SVG: `npm run icons`. O script usa `@resvg/resvg-wasm` e não depende de binários nativos.

## Estrutura

- `app/`: abas e rotas do Expo Router.
- `src/api/`: protocolo WebSocket, cliente, registro de pedidos, heartbeat, política de reconexão,
  códigos de fechamento, reducer e consulta da prévia HTTP sem React.
- `src/store/`: ligação entre cliente e telas com Zustand.
- `src/discovery/`: descoberta mDNS, validação da versão do protocolo e implementação vazia de fallback.
- `src/pairing/`: parser e validação dos links `fourclip://pair`.
- `src/storage/`: tokens por computador no SecureStore e lista dos 4clips usados, incluindo apelidos e portas HTTP.
- `src/components/`: botões, cartões de input, quadros, badges, fader, ícones SVG e estrutura de tela.
- `src/screens/`: Inputs, Áudio, Hinário com seções para estrofes, busca e fila editável, conexão dividida
  por forma de acesso e polling da prévia enquanto a tela está focada.
- `src/theme/`: paleta, tipografia, raios e espaçamentos do tema escuro.
- `src/i18n/`: catálogo pt-BR, catálogo inglês com as mesmas chaves e seleção pelo idioma do aparelho.
- `assets/`: SVG de origem e PNGs de ícone, ícone adaptativo e splash.
- `scripts/icons.mjs`: gera os PNGs com WebAssembly.
- `docs/PEDIDOS-AO-4CLIP.md`: extensões necessárias no 4clip e formatos sugeridos.
- `tools/fake-fourclip/`: servidor WebSocket/HTTP de demonstração, funções simuladas, estado de exemplo
  e comandos de console para desenvolver sem iniciar o 4clip real.

`node_modules`, cache do Expo e cobertura ficam fora do Git.
