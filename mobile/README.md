# Take Remoto

App iOS e Android para controlar o Take pela rede local durante eventos ao vivo. A primeira etapa inclui conexão por rede, QR, código ou token; estado em tempo real; controle de inputs e mixer; e leitura do evento `hymn.changed`.

O app usa Expo SDK 58, React Native, TypeScript strict, Expo Router e Zustand. O módulo mDNS é nativo, portanto o app roda em um **development client**, não no Expo Go.

## Rodar

Execute os comandos abaixo a partir desta pasta (`mobile/`).

```sh
npm install
```

### Criar o development client na nuvem

Os builds devem rodar no EAS Build, nos servidores da Expo. Não use `expo run:ios`, `expo run:android`, `expo prebuild`, simulador ou emulador para este projeto.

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

Os testes do cliente WebSocket e do store usam sockets falsos. A verificação da prévia usa `fetch` falso; os testes do reducer, do parser do QR e do limitador de fader também são locais.

Para regenerar o ícone, ícone adaptativo e splash a partir do SVG: `npm run icons`. O script usa `@resvg/resvg-wasm` e não depende de binários nativos.

## Estrutura

- `app/`: abas e rotas do Expo Router.
- `src/api/`: protocolo WebSocket, cliente, registro de pedidos, heartbeat, política de reconexão,
  códigos de fechamento, reducer e detecção da prévia HTTP sem React.
- `src/store/`: ligação entre cliente e telas com Zustand.
- `src/discovery/`: descoberta mDNS e implementação vazia de fallback.
- `src/pairing/`: parser e validação dos links `take://pair`.
- `src/storage/`: tokens por computador no SecureStore e lista dos Takes usados, incluindo apelidos e portas HTTP.
- `src/components/`: botões, cartões de input, quadros, badges, fader, ícones SVG e estrutura de tela.
- `src/screens/`: Inputs, Áudio, Hinário, conexão dividida por forma de acesso e polling da prévia
  enquanto a tela está focada.
- `src/theme/`: paleta, tipografia, raios e espaçamentos do tema escuro.
- `src/i18n/`: catálogo pt-BR, catálogo inglês com as mesmas chaves e seleção pelo idioma do aparelho.
- `assets/`: SVG de origem e PNGs de ícone, ícone adaptativo e splash.
- `scripts/icons.mjs`: gera os PNGs com WebAssembly.
- `docs/PEDIDOS-AO-TAKE.md`: extensões necessárias no Take e formatos sugeridos.

`node_modules`, cache do Expo e cobertura ficam fora do Git.
