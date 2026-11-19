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

2. Vincule este projeto à conta Expo. Na primeira configuração, o EAS CLI pode pedir a criação ou seleção de um projeto:

   ```sh
   npx eas-cli@latest build:configure
   ```

3. Gere o development client na nuvem, escolhendo a plataforma:

   ```sh
   npx eas-cli@latest build --profile development --platform android
   npx eas-cli@latest build --profile development --platform ios
   ```

4. Instale o artefato do EAS no aparelho. Com o app instalado, inicie o servidor JavaScript:

   ```sh
   npx expo start --dev-client
   ```

O perfil `development` do [eas.json](./eas.json) já inclui `expo-dev-client` e distribuição interna. Os artefatos iOS e Android precisam ser gerados separadamente.

## Testes e qualidade

```sh
npx tsc --noEmit
npx eslint .
npx jest
```

Os testes do cliente WebSocket e do store usam sockets falsos. A verificação da prévia usa `fetch` falso; os testes do reducer, do parser do QR e do limitador de fader também são locais.

## Estrutura

- `app/`: abas e rotas do Expo Router.
- `src/api/`: protocolo WebSocket, cliente, registro de pedidos, heartbeat, política de reconexão,
  códigos de fechamento, reducer e detecção da prévia HTTP sem React.
- `src/store/`: ligação entre cliente e telas com Zustand.
- `src/discovery/`: descoberta mDNS e implementação vazia de fallback.
- `src/pairing/`: parser e validação dos links `take://pair`.
- `src/storage/`: tokens por computador no SecureStore e lista dos Takes usados.
- `src/components/`: botões, cartões de input, quadros, badges, fader, ícones SVG e estrutura de tela.
- `src/screens/`: Inputs, Áudio, Hinário, conexão dividida por forma de acesso e polling da prévia
  enquanto a tela está focada.
- `src/theme/`: paleta, tipografia, raios e espaçamentos do tema escuro.
- `src/i18n/pt-BR.ts`: textos apresentados pelo app em um único módulo.
- `docs/PEDIDOS-AO-TAKE.md`: extensões necessárias no Take e formatos sugeridos.

`node_modules`, cache do Expo e cobertura ficam fora do Git.
