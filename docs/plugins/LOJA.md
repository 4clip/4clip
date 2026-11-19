# Loja de plugins do Take — desenho

Estado: direção aprovada em 18/11/2026. O lado do Take (cliente e tela) foi implementado em
18/11/2026; o servidor da loja ainda não existe. Depende dos plugins instaláveis
([SISTEMA-DE-PLUGINS.md](SISTEMA-DE-PLUGINS.md#plugins-instaláveis-processo-separado)).
Protótipo visual: [prototipo-loja.html](prototipo-loja.html).

## Objetivo

Um lugar só para:

- **quem opera o Take** encontrar, instalar e atualizar plugins (no site e dentro do Take);
- **desenvolvedores** publicarem os seus, com revisão antes de chegar às igrejas;
- **o Take** saber o que é compatível, baixar com segurança e avisar de versões recolhidas.

O Meu Hinário é o primeiro plugin. O desenho já conta com vários.

## Decisões

| Tema | Decisão |
|---|---|
| Stack | **Monólito Laravel + Inertia (Vue 3) com SSR**, como o Meu Hinário. Endpoints JSON no mesmo app quando o Take precisar (`/api/v1/...`). |
| Arquivos | Pacotes, ícones e capturas em armazenamento de objetos (S3/R2) atrás de CDN. Download nunca passa pelo PHP. |
| Cobrança | **Só plugins gratuitos no começo.** O modelo de dados deixa espaço para preço e licença por conta depois. |
| Quem publica | **Desenvolvedores convidados no começo** (o Meu Hinário e mais dois ou três). Cadastro aberto com revisão manual depois. |
| Confiança | Toda versão publicada é **revisada e assinada pela loja** (ed25519). O Take só instala da loja o que tem essa assinatura. |
| Domínio | A decidir: o Take embute a URL do catálogo e a chave pública da loja, então o domínio precisa existir antes da etapa 8 do sistema de plugins. Abaixo: `[DOMINIO]`. |

## Quem usa e o que faz

### Operador (igreja)

- **Vitrine** (`/`): destaques, categorias (Letras e Bíblia, Placar e esporte, Avisos,
  Integrações, Utilidades), busca.
- **Página do plugin** (`/plugins/{slug}`): o que faz em uma frase, capturas **dentro do Take**,
  como usar, permissões em linguagem simples, compatibilidade (versão do Take, macOS/Windows),
  histórico de versões, desenvolvedor.
- **Instalar:** botão "Abrir no Take" (`take://plugin/<id>`) que abre a instalação no app;
  para quem ainda não tem o Take, o botão leva ao download do Take.
- Conta só para avaliar ou (no futuro) para plugins pagos. Instalar não exige conta.

### Desenvolvedor

1. **Convite → conta de desenvolvedor**: nome público, site, contato, aceite dos termos e
   **prefixo de ids** reservado (`br.com.meuhinario`). Ids de outro prefixo são recusados.
2. **Novo plugin**: nome, slug, categoria, descrição, ícone, capturas.
3. **Enviar versão**: sobe o `.takeplugin`. Uma fila valida e mostra o resultado na hora:
   - `plugin.json` válido; id dentro do prefixo; versão maior que a última publicada;
   - faixa de `ApiVersion` aceita pelo Take atual;
   - executável para cada plataforma declarada; no macOS, assinatura e notarização conferidas;
   - QML importa só os módulos permitidos;
   - tamanho, antivírus, hash.
4. **Revisão** (manual): notas de versão, permissões e comportamento. Resultado com
   comentário: aprovada, ou "precisa de ajuste" com o motivo.
5. **Publicação**: a loja assina o pacote, publica no canal escolhido (`estável` ou `beta`) e,
   opcionalmente, em lançamento gradual (10% → 50% → 100%).
6. **Painel**: instalações por versão e plataforma, falhas reportadas pelo Take (só com
   consentimento do operador), avaliações.

### Administração

Fila de revisão, convites, recolher versão (o Take avisa quem tem e oferece a anterior),
suspender desenvolvedor, rotação da chave de assinatura.

## Contrato com o Take

```
GET /api/v1/catalog?take=1.4.0&platform=macos-arm64&channel=stable
→ { generatedAt, plugins: [{ id, name, summary, icon, category, publisher,
     latest: { version, apiMin, apiMax, size, sha256, url, signature, releasedAt },
     recalled: ["1.2.0"] }] }

GET /api/v1/plugins/{id}               detalhes, capturas, versões
POST /api/v1/installs                  { id, version, platform } anônimo, para estatística
POST /api/v1/crash-reports             só com consentimento; sem dados do evento nem do preset
```

- O catálogo é **estático por combinação** (versão do Take, plataforma, canal) e fica em cache
  na CDN; o Laravel só regenera ao publicar ou recolher.
- O Take confere `sha256` do arquivo e `signature` (sobre o hash) com a chave pública embutida.
  Duas chaves públicas válidas ao mesmo tempo permitem rotação sem quebrar Takes antigos.
- A chave privada nunca fica no banco nem no disco do servidor web: serviço de chaves (KMS) ou,
  no mínimo, um segredo isolado usado só pelo job de assinatura.

### Integração no Take (implementada)

- `take_plugin_store` (`src/plugins/store`): `GET /api/v1/catalog` e `GET /api/v1/plugins/{id}`
  com `take`, `platform` e `channel` na query e `Accept-Language` com o idioma do Take. Itens
  inválidos do catálogo são descartados e o resto continua valendo; `publisher` pode vir como
  texto ou objeto `{name, site, verified}`.
- Endereço da loja em Configurações › Plugins › Loja (`plugins/storeUrl`; vazio = "Loja não
  configurada"). Só https; http só para `127.0.0.1`, `localhost` e `::1` (desenvolvimento e
  testes). Redirecionamento só para algo tão seguro quanto.
- Download do pacote: limite de tamanho (o `size` do catálogo, teto 256 MiB), sha256 conferido
  durante o download, depois a assinatura (obrigatória) e a instalação. O pacote é conferido
  contra o que o catálogo anunciava quando o download começou; trocar o endereço da loja cancela
  os downloads em andamento.
- Atualização com as mesmas permissões (ou menos) instala sozinha e entra quando o plugin sair do
  ar ("Atualização pronta"; a loja não oferece baixar de novo). Se o pacote novo pede permissão
  que a versão instalada não tinha, o Take mostra o pacote (o mesmo diálogo de "Instalar de
  arquivo…") e só instala com a confirmação do operador.
- A página do plugin mostra as capturas (`screenshots`). Os filtros por categoria da vitrine do
  protótipo ficam para uma etapa seguinte (o catálogo já traz `category`, mostrado no cartão).
- A tela Loja do Take segue o tema do Take: conferir nos dois temas (escuro e claro).
- Sem loja no ar, a tela mostra "Loja indisponível" com o motivo e a instalação de arquivo
  continua funcionando.
- O Take não manda estatística nem relatório de falhas (ainda).

Formato dos detalhes (`GET /api/v1/plugins/{id}`), definido pelo Take:

```json
{
  "id": "br.com.meuhinario",
  "name": "Meu Hinário",
  "summary": "Busque qualquer hino e mostre a letra no telão e na câmera ao mesmo tempo.",
  "description": "Parágrafos em texto simples, separados por linha em branco.",
  "icon": "/media/meuhinario/icon.png",
  "category": "letras-e-biblia",
  "publisher": { "name": "Meu Hinário", "site": "https://meuhinario.com.br", "verified": true },
  "howTo": [{ "title": "Adicione o input", "text": "Adicionar input › Plugins › Hinário." }],
  "permissions": [{ "permission": "network:meuhinario.com.br",
                    "reason": "Para buscar hinos e baixar seus hinários e configurações." }],
  "compatibility": { "takeMin": "1.0.0", "platforms": ["macos-arm64", "windows-x64"],
                     "requirements": ["Conta Meu Hinário gratuita"] },
  "screenshots": [{ "url": "/media/meuhinario/telao.png", "caption": "Telão: 4 linhas" }],
  "versions": [{ "version": "1.0.0", "releasedAt": "2026-11-18T00:00:00Z",
                 "channel": "stable", "notes": "Primeira versão.", "recalled": false }],
  "latest": { "version": "1.0.0", "apiMin": 1, "apiMax": 1, "size": 1234567,
              "sha256": "<64 hex>", "url": "/files/…", "signature": "<base64>",
              "releasedAt": "2026-11-18T00:00:00Z" }
}
```

Obrigatórios: `id` e `name`. `latest` fica ausente quando não há pacote para a plataforma (a
página aparece sem Instalar). Textos simples, sem HTML. O texto de cada permissão em linguagem
simples é do Take; a loja manda só a justificativa (`reason`). A assinatura e o hash do
conteúdo seguem [SISTEMA-DE-PLUGINS.md](SISTEMA-DE-PLUGINS.md#implementação-dos-plugins-instaláveis-18112026).

## Modelo de dados (início)

| Tabela | Campos principais |
|---|---|
| `publishers` | nome, slug, site, verificado, `id_prefix` |
| `publisher_members` | usuário, publisher, papel (dono, membro) |
| `plugins` | publisher, `plugin_id` (o do manifesto), slug, nome, resumo, descrição, categoria, ícone |
| `plugin_media` | capturas e vídeo curto, ordem, legenda |
| `plugin_versions` | versão, `api_min`/`api_max`, notas, canal, situação (`enviado` → `validando` → `em_revisao` → `publicado` / `recusado` / `recolhido`), rollout % |
| `plugin_builds` | versão, plataforma, arquivo, tamanho, sha256, assinatura |
| `plugin_permissions` | versão, permissão, justificativa escrita pelo desenvolvedor |
| `reviews` | versão, revisor, resultado, comentário |
| `install_counts` | plugin, versão, plataforma, dia, total (agregado, sem IP) |

Preço, licenças e repasse entram depois em tabelas próprias, sem mudar estas.

## Direção visual

A preocupação é real: páginas feitas no automático saem todas iguais. A loja segue a mesma
identidade do site do Take (`site/index.html`) e estas regras:

**Identidade**

- Base escura do Take (`#0B0C0F`, superfícies `#14161B`/`#1A1D23`), títulos em **Archivo**
  larga e pesada (`font-stretch` 112–125%, tracking negativo), corpo em Inter, **JetBrains Mono**
  para ids, versões, hashes e tamanhos.
- **A linguagem é a de uma mesa de corte**: o verde de preview e o vermelho de ao vivo têm
  significado, não são decoração. Verde = instalado/compatível; vermelho = ao vivo/recolhido;
  âmbar = atualização. Cartões de plugin parecem **inputs do switcher** (quadro 16:9 com a
  captura real, número, tally na borda).
- Capturas **reais do plugin dentro do Take**, nunca ilustração genérica.

**Composição**

- Grade editorial assimétrica (12 colunas, blocos de largura desigual), fios finos de 1 px,
  números grandes como elemento gráfico, muito respiro.
- A vitrine abre com um **multiview** dos plugins em destaque (como o multiview do Take), não
  com um herói centralizado de dois botões.
- Texto curto e concreto, escrito para voluntário de igreja: "Mostra a letra do hino no
  telão e na câmera, juntos." em vez de frase de efeito.

**O que não entra** (sinais de página feita no automático)

- Gradiente roxo/azul, bolhas desfocadas, vidro fosco, brilho em tudo.
- Grade de 3 colunas com ícone + título + frase para "recursos".
- Números inventados ("10.000+ igrejas"), depoimentos inventados, logos de "quem confia".
- Emoji, ícones de estrelas brilhando, "Desbloqueie o poder de…".
- Cartões todos do mesmo tamanho em fila infinita.

**Movimento**

Pouco e com função: tally acende ao passar o mouse, troca de captura com corte seco (como um
CUT), entrada do título como no site. Tudo desligado com `prefers-reduced-motion`.

**Processo**

1. O protótipo ([prototipo-loja.html](prototipo-loja.html)) é aprovado **antes** do código.
2. Cada página nova ganha o seu protótipo no mesmo padrão e só vira Vue depois de aprovada.
3. Componentes (cartão de plugin, selo de compatibilidade, linha de versão, bloco de
   permissão) saem do protótipo e são reaproveitados; nada de estilo solto por página.
4. Conferência visual de cada página contra o protótipo, em desktop e celular (o site só tem
   tema escuro; a tela Loja dentro do Take tem os dois temas do Take).

## Etapas

1. **Protótipo** da vitrine, página do plugin e painel do desenvolvedor (aprovação).
2. **Base**: projeto Laravel + Inertia + SSR, contas, convites, publishers, plugins, tokens
   de design, componentes do protótipo.
3. **Envio e validação** do `.takeplugin` em fila, armazenamento no S3/R2.
4. **Revisão, assinatura e publicação**; catálogo estático na CDN.
5. **Vitrine e página do plugin** públicas; `take://` para abrir no Take.
6. **Integração no Take**: tela Loja em Configurações › Plugins (etapa 8 do sistema de plugins).
7. **Painel do desenvolvedor**: estatísticas, recolher versão, canal beta, lançamento gradual.
