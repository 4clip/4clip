# Como funciona o 4clip

Guia para quem chega ao projeto. Explica o que é o produto, quais são as peças, como elas
conversam e o caminho da pessoa do download até o culto no ar.

Data de referência: 26/11/2026 (depois da saída do site para `4clip/site` e de `4clip/4clip`
virar privado). Para publicar, veja [DEPLOY.md](DEPLOY.md). Para acompanhar a
saúde da VPS, veja [MONITORAMENTO.md](MONITORAMENTO.md).

## O que é o 4clip

O 4clip é um switcher de vídeo ao vivo para igrejas. Ele roda no computador da equipe de mídia
e faz o trabalho de uma mesa de corte: preview e program, transições, títulos, mixer de áudio,
gravação, telão e transmissão para a internet.

- O fluxo de trabalho segue o do vMix.
- O motor de vídeo é a libobs (a base do OBS, versão 33.0.1). Existe também um motor simulado,
  usado em desenvolvimento (`FOURCLIP_ENGINE=simulated`).
- O foco é o culto e os eventos da igreja: programação do culto (rundown), plugins como o Meu
  Hinário e a Bíblia, gravação e transmissão.
- Versão publicada hoje: **0.2.1** (Latest em `4clip/downloads` desde 26/11/2026).
- Identificadores técnicos: namespace C++ `fourclip`, variáveis `FOURCLIP_*`, link `fourclip://`,
  mDNS `_fourclip._tcp`, bundle `io.fourclip.studio`, presets `.4clip` e plugins `.4clipplugin`.
- O app ainda abre os dados da 0.1.x, que usava outro nome: presets antigos abrem e as
  configurações e a pasta de dados são copiadas na primeira abertura (`LegacyAiroData::migrate()`,
  teste `tst_legacyairo`). Fora isso, o nome antigo não deve aparecer em lugar nenhum.

### O que o app faz (resumo)

| Área | Recursos |
|---|---|
| Corte | Preview/program, transições, T-bar, FTB, overlays 1 a 4 |
| Inputs | Câmera, mídia, títulos, Navegador, Stream (SRT, RTMP, HLS), NDI |
| Áudio | Mixer com buses A a E |
| Saídas | Saídas externas 1 a 4 (monitor, janela, NDI, SDI ou câmera virtual), multiview |
| Gravação | Gravação, MultiCorder (ISO), replay, envio para a nuvem (S3 e compatíveis, Google Drive) |
| Transmissão | RTMP/RTMPS |
| Organização | Programação (rundown), playlist, presets `.4clip` |
| Integração | API local (WebSocket, HTTP e obs-websocket), webhooks, plugins (Meu Hinário, Bíblia, Placar) |
| Conta | Assinatura (licença) e atualização automática |

Os detalhes de cada item estão em [ARCHITECTURE.md](ARCHITECTURE.md).

### Termos usados aqui

| Termo | Significado |
|---|---|
| Preview / program | Preview é a imagem preparada para entrar; program é o que está no ar |
| Overlay | Camada por cima da imagem principal (título, logo, letra do hino) |
| Bus | Saída de áudio separada no mixer (A a E), por exemplo para a gravação |
| MultiCorder (ISO) | Gravação de cada câmera em arquivo separado, além do program |
| Feed de atualização | Arquivo `4clip-update.json` que diz ao app qual é a versão mais nova e onde baixá-la |
| Código do dispositivo | Código curto que o app mostra para a pessoa aprovar o login no navegador |
| Edge | O Caddy único da VPS (`edge-caddy`), que cuida do HTTPS de todos os domínios |
| Asaas | Serviço de cobrança usado pela conta (cartão e Pix) |
| Carência | Dias extras de uso depois de uma renovação não paga |

## As peças

| Peça | O que é | Onde mora |
|---|---|---|
| **App desktop** | O switcher (C++20, Qt 6, QML, libobs) para macOS, Windows e Linux | Repositório privado `4clip/4clip` (local: `/Users/jeidison/studio`) |
| **Site** | Página estática com apresentação, downloads e documentação da API (`docs.html`) | Repositório privado `4clip/site` (local: `/Users/jeidison/Projects/4clip-site`), com as rotas do edge; no ar em https://4clip.io, publicado pela própria VPS em `/srv/sites/4clip` a cada commit na `main` |
| **Downloads** | Releases públicas com os pacotes, o feed de atualização e o `SHA256SUMS.txt` | Repositório público `4clip/downloads` (só `README.md` e GitHub Releases) |
| **Conta e licenças** | Cadastro, assinatura (Asaas), login do app e emissão das licenças | https://conta.4clip.io, Laravel + SQLite no repositório privado `4clip/conta` (local: `/Users/jeidison/Projects/4clip-conta`) |
| **Edge (Caddy global)** | Recebe as portas 80/443 da VPS e encaminha para cada projeto | Container `edge-caddy`; fonte em `/Users/jeidison/Projects/vps-hinario`, cópia em `/srv/edge` |
| **App mobile "4clip Remoto"** | Controle remoto do 4clip pelo celular, na rede local | Pasta `mobile/` deste repositório (Expo/React Native, bundle `io.fourclip.remoto`) |
| **Plugins** | Meu Hinário, Bíblia, Placar e plugins externos `.4clipplugin` | Contrato em `src/plugins/api`, host em `src/plugins/host`; documentação em [plugins/](plugins/) |
| **Nuvem de gravações** | Envio das gravações para o S3 (e compatíveis) ou o Google Drive da igreja | Configurado no app; veja [NUVEM.md](NUVEM.md) |

Observações:

- O site, a conta e o Meu Hinário dividem a mesma VPS (82.112.244.150, Hostinger). O DNS fica no
  hPanel da Hostinger. Na VPS, `meuhinario.com.br` é servido pelo projeto Docker
  `meuhinario-staging` (alias `meuhinario-http` na rede `edge`); a conta, pelo `4clip-conta`
  (alias `4clip-conta-http`).
- Acesso à VPS: `ssh root@82.112.244.150` com a chave `~/.ssh/id_ed25519`. Mexer no `edge-caddy`
  afeta todos os sites, inclusive o Meu Hinário.
- `www.4clip.io` redireciona para `4clip.io`.
- O site mora só em `4clip/site`. A pasta `site/` que ainda existe (não versionada) neste
  repositório é uma cópia antiga; não edite o site por ela. `4clip/downloads` não tem mais o site.
- `4clip/4clip` é privado. O app leva a libobs (GPL): quem recebe o app e pede o código tem de
  recebê-lo. O canal para esses pedidos ainda não foi definido (o natural é o `contato@4clip.io`).
- O repositório `4clip/.github` só guarda o perfil da organização.
- Não existe um serviço de nuvem próprio do 4clip. As gravações vão direto do app para o S3 ou o
  Google Drive da própria igreja. O Google Drive só fica disponível com um client ID do Google
  (`FOURCLIP_GOOGLE_CLIENT_ID`, no build ou como variável de ambiente ao abrir o app; o
  `FOURCLIP_GOOGLE_CLIENT_SECRET` é opcional). O CI não passa nenhum dos dois, então o build
  oficial sai com o Drive desligado ("Falta configurar o client ID do Google").
- O app mobile não usa a internet: acha o 4clip pela rede local (mDNS), conecta por QR, código ou
  token e usa a API local. Ele ainda não está publicado em loja.
- O plugin do Meu Hinário fala com o serviço do Meu Hinário, que tem login próprio
  ([plugins/MEU-HINARIO.md](plugins/MEU-HINARIO.md)).

## Como as peças conversam

Setas para a VPS passam sempre pelo `edge-caddy` (HTTPS). No diagrama, as setas do app vão direto
à conta e ao Meu Hinário só para simplificar.

```mermaid
flowchart LR
    subgraph Igreja["Computador da igreja"]
        APP["App 4clip<br/>(desktop)"]
    end
    CEL["4clip Remoto<br/>(celular)"]
    NAV["Navegador<br/>da pessoa"]

    subgraph VPS["VPS 82.112.244.150"]
        EDGE["edge-caddy<br/>(HTTPS)"]
        SITE["Site estático<br/>/srv/sites/4clip"]
        CONTA["Conta 4clip<br/>(Laravel + SQLite)"]
        HINARIO["Meu Hinário"]
    end

    GH["GitHub<br/>4clip/downloads<br/>(releases e feed)"]
    CI["GitHub Actions<br/>4clip/4clip (privado)"]
    SRC["GitHub<br/>4clip/site (privado)"]
    ASAAS["Asaas<br/>(cobrança)"]
    DESTINOS["YouTube, Facebook etc.<br/>(RTMP/RTMPS)"]
    NUVEM["S3 / Google Drive"]

    %% Todo acesso de fora à VPS (navegador e app) passa pelo edge-caddy.
    NAV -->|4clip.io| EDGE
    NAV -->|conta.4clip.io| EDGE
    EDGE --> SITE
    EDGE --> CONTA
    EDGE --> HINARIO
    SITE -->|links de download| GH
    SITE -.->|timer da VPS busca a main| SRC
    CI -->|pacotes e feed assinado| GH
    APP -->|feed + .sig e pacotes| GH
    APP -->|código do dispositivo e licença| CONTA
    CONTA <-->|assinatura e webhook| ASAAS
    APP -->|plugin Meu Hinário| HINARIO
    CEL -->|rede local: WebSocket/HTTP| APP
    APP -->|transmissão| DESTINOS
    APP -->|gravações| NUVEM
```

## O caminho do usuário, passo a passo

### 1. Baixa no site

A pessoa abre https://4clip.io e escolhe o sistema. Os botões apontam para os links fixos da
última release de `4clip/downloads` (hoje, v0.2.1):

- `https://github.com/4clip/downloads/releases/latest/download/4clip-macOS-arm64.dmg`
- `https://github.com/4clip/downloads/releases/latest/download/4clip-Windows-x64.zip`
- `https://github.com/4clip/downloads/releases/latest/download/4clip-Linux-x86_64.AppImage`

### 2. Instala

| Sistema | Pacote | Observação |
|---|---|---|
| macOS (Apple Silicon) | `.dmg` | Assinatura só ad-hoc, sem notarização: a primeira abertura pede liberação manual ([INSTALAR-MACOS.md](INSTALAR-MACOS.md)) |
| Windows x64 | `.zip` portátil | Sem instalador e sem assinatura de código: o SmartScreen avisa. Sem fonte Navegador e sem MIDI |
| Linux x86_64 | `.AppImage` | Sem fonte Navegador, sem captura de tela no Wayland puro (só pelo XWayland) e sem MIDI |

### 3. Abre o app

O app abre direto no switcher. Se a pessoa usava a 0.1.x, as configurações e os dados antigos
são copiados na primeira abertura.

### 4. Entra pelo navegador com um código

O app não pede senha. O login segue o modelo de "código do dispositivo", o mesmo da TV que pede
para você entrar num site (RFC 8628):

1. O app pede um código a `conta.4clip.io` (`POST /api/v1/device-codes`) e mostra um código de
   8 letras. O código vale 10 minutos.
2. A pessoa abre `conta.4clip.io/dispositivo` no navegador, entra na conta (ou se cadastra e
   confirma o e-mail) e autoriza ou recusa.
3. O app consulta a conta a cada 5 segundos. Na aprovação, recebe um token de 365 dias que só
   serve para pedir licença.

### 5. Assina

- Teste grátis de **15 dias**, sem cartão. Um teste por conta e um por computador.
- Depois, plano **mensal (R$ 59,90)** ou **anual (R$ 599)**, pago pelo Asaas com cartão ou Pix,
  na página `conta.4clip.io/assinatura`.
- Uma assinatura vale para **1 computador** por vez. Dá para trocar de computador até 3 vezes
  em 30 dias ("Usar neste computador").
- O acesso só muda quando o Asaas confirma o pagamento pelo webhook.
- Cancelar mantém o período já pago.

Desde 26/11/2026 a conta usa o Asaas de produção, envia e-mail por SMTP (`contato@4clip.io`) e
protege cadastro, login e "esqueci a senha" com o Turnstile da Cloudflare. A configuração fica na
variável `ENV_FILE` do `4clip/conta` ([DEPLOY.md, seção da conta](DEPLOY.md#4-conta-conta4clipio)).

### 6. Recebe uma licença assinada

O app envia um hash do identificador do computador, o nome do computador e a versão do app
(`POST /api/v1/license`). A conta devolve uma **licença assinada com Ed25519**:

- formato `base64url(JSON).base64url(assinatura)`;
- traz o estado (teste, ativa, carência, cancelada, vencida), o plano e as datas;
- traz um `kid`, que permite trocar de chave sem quebrar os apps instalados.

A chave privada (id `2026-11`) fica na configuração de produção da conta, a variável `ENV_FILE`
do `4clip/conta` (`FOURCLIP_LICENSE_PRIVATE_KEY`), e é gravada no `.env` da VPS a cada deploy. O
antigo `/etc/4clip-conta/license.pem` saiu da VPS.

### 7. O app confere a licença sem internet

- A chave pública entra no app na hora do build, pelo secret `FOURCLIP_LICENSE_PUBLIC_KEYS`. O app
  confere a assinatura localmente, sem precisar do servidor.
- A licença vale até **30 dias sem internet**. Uma renovação não paga tem **7 dias de carência**,
  com aviso na última semana.
- Atrasar o relógio do computador não estende a licença: o app guarda a maior hora já vista.
- O app renova a licença ao abrir e a cada 6 horas.
- O bloqueio só é decidido **na abertura**. Com o app aberto, nada é cortado no meio do culto.
- Builds sem chave pública (desenvolvimento ou quem compila o próprio código) não conferem
  licença.

> A **0.2.1** é a primeira versão compilada com o endereço `https://conta.4clip.io` e a chave
> pública (o binário ainda não foi conferido). A 0.2.0 não confere licença.

O desenho completo está em [LICENCA-DESENHO.md](LICENCA-DESENHO.md). A seção de decisões desse
documento está parcialmente desatualizada (fala em GitHub Pages, domínio indefinido e deploy pelo
Actions).

### 8. Recebe atualizações assinadas

- O app procura versão nova 2 minutos depois de abrir e depois uma vez por dia, em
  `https://github.com/4clip/downloads/releases/latest/download/4clip-update.json`.
- O feed vem com um `.sig`. O app confere a assinatura Ed25519 com a chave embutida em
  `src/update/UpdateKeys.cpp` **antes** de ler o feed.
- O pacote baixado só é mantido se o SHA-256 bater com o do feed.
- O download só acontece a pedido e nunca com algo no ar. A instalação acontece ao fechar o app
  ou em "Reiniciar e instalar".
- A pessoa pode pular uma versão.

Detalhes em [ATUALIZACOES.md](ATUALIZACOES.md).

```mermaid
sequenceDiagram
    participant P as Pessoa
    participant S as 4clip.io
    participant G as GitHub (downloads)
    participant A as App 4clip
    participant C as conta.4clip.io
    participant X as Asaas

    P->>S: abre o site
    S->>G: link do pacote
    G-->>P: .dmg / .zip / .AppImage
    P->>A: instala e abre
    A->>C: pede código do dispositivo
    C-->>A: código de 8 letras
    P->>C: entra e autoriza o código
    A->>C: troca o código por token
    A->>C: pede licença (hash do computador)
    C-->>A: licença assinada (Ed25519)
    P->>C: assina o plano
    C->>X: cria a assinatura
    X-->>C: webhook de pagamento
    A->>C: renova a licença (abertura e a cada 6 h)
    A->>G: feed de atualização + .sig
    G-->>A: pacote novo (SHA-256 conferido)
```

## Por dentro do app

O app é dividido em camadas com regras fixas: o QML só apresenta, os controladores guardam as
regras e o motor (`Engine`) é a única porta para vídeo e áudio. Código da libobs só entra em
`src/obs/`.

```
qml/ ─► App (AppController) ─► controllers/ ─► Engine ◄─ SimulatedEngine / ObsEngine
                    └─► models/ ◄─┘            core/ (domínio puro)
```

O `ObsEngine` (libobs) fica em `src/obs/`. Nos testes, o motor é o `FakeEngine`
(`tests/FakeEngine.h`).

Os detalhes não se repetem aqui. Leia:

- [ARCHITECTURE.md](ARCHITECTURE.md): camadas, controladores, mapeamento vMix para libobs,
  licença, atualização e roteiro.
- [Regras do projeto](../CLAUDE.md), arquivo na raiz: camadas, C++, QML, testes e definição de
  pronto.
- [BUILD.md](BUILD.md): como compilar e empacotar.

## Como uma versão chega ao usuário (resumo)

1. Sobe a versão no `CMakeLists.txt` e cria a tag `vX.Y.Z` (`git push origin vX.Y.Z`). Com
   `4clip/4clip` privado, o Actions consome minutos pagos: enquanto a cobrança da organização
   estiver bloqueada, os passos 2 e 3 não rodam.
2. O `release.yml` chama o `build.yml`, que compila Linux, Windows e macOS, cria a release em
   `4clip/4clip` e gera o feed `4clip-update.json` assinado com o secret
   `FOURCLIP_UPDATE_SIGNING_KEY`.
3. A release é copiada para `4clip/downloads`. O workflow faz isso sozinho só com o secret
   `PUBLIC_RELEASES_TOKEN`, que não existe: hoje a cópia e o `SHA256SUMS.txt` são feitos à mão.
4. O site recebe a versão e os tamanhos novos num commit na `main` de `4clip/site`; a VPS publica
   sozinha.

O passo a passo está em [DEPLOY.md](DEPLOY.md), com o
[checklist de release](DEPLOY.md#checklist-de-release).

### E a conta e o site?

- **Conta (`conta.4clip.io`):** o CI do repositório privado `4clip/conta` não roda, por limite de
  cobrança da conta do GitHub. O deploy sai do Mac com `bash deploy/production/publicar.sh` no
  clone da conta: ele leva o `.env` da variável `ENV_FILE` e roda o `install-release.sh` como root
  na VPS, que também grava um backup em `/var/backups/4clip-conta`. Veja
  [DEPLOY.md, seção da conta](DEPLOY.md#4-conta-conta4clipio) e o `docs/DEPLOY.md` do repositório
  `4clip/conta`.
- **Site (`4clip.io`):** commit na `main` de `4clip/site`. Na VPS, o timer `4clip-site-sync` busca
  a `main` a cada minuto (chave de deploy somente leitura) e publica em `/srv/sites/4clip`. O timer
  ainda espera a organização habilitar deploy keys; até lá a publicação é manual. Veja
  [DEPLOY.md, seção do site](DEPLOY.md#3-site-4clipio).

## Quando algo dá errado: por onde começar

Primeiro descubra se é **um serviço só ou o edge inteiro**. Se 4clip.io, conta e Meu Hinário
caíram juntos, o problema é o `edge-caddy`, o DNS ou a máquina. O roteiro completo está em
[MONITORAMENTO.md, Roteiro de incidente](MONITORAMENTO.md#roteiro-de-incidente).

| Sintoma | Peça envolvida | Onde olhar |
|---|---|---|
| 4clip.io fora do ar | Site e `edge-caddy` | [Site fora](MONITORAMENTO.md#site-fora-4clipio) |
| Todos os domínios fora (4clip.io, conta, Meu Hinário) | `edge-caddy`, DNS ou a VPS | [Edge fora](MONITORAMENTO.md#edge-fora-todos-os-sites) |
| App não entra ou não renova a licença | Conta (`conta.4clip.io`) | [Conta fora](MONITORAMENTO.md#conta-fora-conta4clipio); a licença já baixada vale até 30 dias sem internet |
| Botão de download quebrado | Release em `4clip/downloads` | [Cópia manual para `4clip/downloads`](DEPLOY.md#cópia-manual-para-4clipdownloads) |
| App não vê a versão nova | Feed de atualização | [Feed de atualização](DEPLOY.md#feed-de-atualização) e [ATUALIZACOES.md](ATUALIZACOES.md) |
| Certificado HTTPS vencendo | `edge-caddy` | [Certificados](MONITORAMENTO.md#certificados) |
| Precisa voltar o banco da conta | SQLite da conta | [Restaurar o backup do SQLite](MONITORAMENTO.md#restaurar-o-backup-do-sqlite-da-conta) |

Regra para incidentes: evite `docker restart edge-caddy`, que derruba todos os sites por alguns
segundos. Prefira `edge-site reload`, que valida a configuração antes de recarregar.

## Pontos em aberto

| Tema | Situação |
|---|---|
| Cobrança do GitHub | Bloqueada: o Actions de `4clip/4clip` e `4clip/conta` (privados) não roda; nenhum build ou release do app sai até resolver Settings › Billing da organização |
| CI da conta | Não roda pela mesma cobrança; deploy pelo `publicar.sh` |
| Configuração da conta | A `ENV_FILE` é variável, não secret: quem lê `4clip/conta` vê a chave de licenças e as senhas |
| Código-fonte (GPL) | `4clip/4clip` é privado; falta definir como entregar o código a quem recebe o app e pede |
| Monitoramento | Não há alerta automático: toda checagem é feita à mão ([MONITORAMENTO.md](MONITORAMENTO.md)) |
| Licença no app | A 0.2.1 é a primeira com licença; o login e a licença contra a conta ainda não foram registrados como conferidos |
| Release | Cópia para `4clip/downloads` e `SHA256SUMS.txt` manuais |
| Site | Deploy automático pronto, mas o timer só liga depois que a organização habilitar deploy keys |
| macOS | Sem Developer ID e sem notarização |
| Windows | Só zip portátil, sem instalador, sem assinatura de código e sem fonte Navegador |
| Cofre de segredos no Windows e no Linux | O código usa o Gerenciador de Credenciais (Windows) e a libsecret (Linux, `libsecret-1-dev` no CI), com `MemorySecretStore` só quando o build sai sem libsecret; falta testar em aparelho. [BUILD.md](BUILD.md) ainda diz que o Linux guarda só na memória |
| App mobile | CI só confere o JavaScript (`mobile.yml`: tsc, eslint, jest); build nativo só pelo EAS Build manual, sem loja e sem resultado registrado do teste em aparelho |
| Licença do código | O repositório não tem arquivo de licença; a intenção é GPL v2, mas o pacote leva componentes só GPL v3; em revisão ([ARCHITECTURE.md](ARCHITECTURE.md), seção "Licença") |
| Backups da conta | Só no deploy e no mesmo disco da VPS; veja [MONITORAMENTO.md](MONITORAMENTO.md) |
| Documentação | O README tem trechos desatualizados (etapa); [docs/plugins/prototipo-loja.html](plugins/prototipo-loja.html) ainda usa imagens da pasta `site/` não versionada |

## Índice dos documentos

### Operação

| Documento | Assunto |
|---|---|
| [DEPLOY.md](DEPLOY.md) | Publicar o app, o site, a conta e o Caddy global (edge) |
| [MONITORAMENTO.md](MONITORAMENTO.md) | Saúde da VPS, logs, certificados, backups e incidentes |
| [COMO-FUNCIONA.md](COMO-FUNCIONA.md) | Este documento |

### App

| Documento | Assunto |
|---|---|
| [ARCHITECTURE.md](ARCHITECTURE.md) | Arquitetura e camadas do app |
| [BUILD.md](BUILD.md) | Build, pacotes e release |
| [ATUALIZACOES.md](ATUALIZACOES.md) | Feed e chaves de atualização |
| [LICENCA-DESENHO.md](LICENCA-DESENHO.md) | Desenho da assinatura e da licença |
| [INSTALAR-MACOS.md](INSTALAR-MACOS.md) | Primeira abertura no Mac |
| [API.md](API.md) | API local (WebSocket, HTTP, obs-websocket) |
| [WEBHOOKS.md](WEBHOOKS.md) | Webhooks |
| [ATALHOS.md](ATALHOS.md) | Atalhos |
| [NUVEM.md](NUVEM.md) | Envio das gravações para a nuvem |
| [ASSISTENTE.md](ASSISTENTE.md) | Proposta de assistente |

### Plugins

| Documento | Assunto |
|---|---|
| [plugins/SISTEMA-DE-PLUGINS.md](plugins/SISTEMA-DE-PLUGINS.md) | Como os plugins funcionam |
| [plugins/SDK.md](plugins/SDK.md) | SDK para plugins externos |
| [plugins/MEU-HINARIO.md](plugins/MEU-HINARIO.md) | Plugin do Meu Hinário |
| [plugins/BIBLIA.md](plugins/BIBLIA.md) | Plugin da Bíblia |
| [plugins/PLACAR.md](plugins/PLACAR.md) | Plugin de placar |
| [plugins/LOJA.md](plugins/LOJA.md) | Loja de plugins (desenho) |

### Fora deste repositório

- Conta (`4clip/conta`): `docs/DEPLOY.md` (deploy pelo `publicar.sh` e `ENV_FILE`) e
  `docs/ASSINATURA.md` (Asaas).
- Site (`4clip/site`): `README.md` (estrutura, i18n e deploy automático).
- Caddy global (`vps-hinario`): `README.md` (contrato do edge e `edge-site`).
- App mobile: [mobile/README.md](../mobile/README.md).
