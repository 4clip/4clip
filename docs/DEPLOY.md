# Deploy do 4clip

Como publicar cada peça do 4clip: o app desktop, o site 4clip.io, a conta conta.4clip.io e as
rotas do Caddy global da VPS. Situação conferida em 26/11/2026 (atualizada depois da saída do site
para `4clip/site` e de `4clip/4clip` virar privado).

Outros documentos:

- [COMO-FUNCIONA.md](COMO-FUNCIONA.md): o que é cada peça e como elas conversam.
- [MONITORAMENTO.md](MONITORAMENTO.md): como saber se está tudo no ar, logs, backups e alertas.
- [BUILD.md](BUILD.md): build e empacotamento do app em cada sistema.
- [ATUALIZACOES.md](ATUALIZACOES.md): feed de atualização e chave de assinatura.
- [LICENCA-DESENHO.md](LICENCA-DESENHO.md): desenho da assinatura e da licença.
- No repositório `4clip/conta`: `docs/DEPLOY.md` (deploy da conta) e `docs/ASSINATURA.md`
  (Asaas e chave das licenças).
- No repositório `4clip/site`: `README.md` (estrutura do site e deploy automático).

> Nunca coloque senhas, tokens ou chaves privadas neste documento, em commits ou em issues.
> Aqui só aparecem os **nomes** das variáveis e dos secrets.

## 1. Visão rápida

| Peça | Onde roda | Como publica |
|---|---|---|
| App desktop (macOS, Windows, Linux) | Computador da igreja | Tag `vX.Y.Z` no `4clip/4clip` → workflow `release` (precisa do Actions pago; seção 7) → cópia (hoje manual) para `4clip/downloads` |
| Feed de atualização (`4clip-update.json` + `.sig`) | Release pública de `4clip/downloads` | Gerado e assinado pelo workflow `release`; vai junto na cópia pública |
| Site `4clip.io` | VPS, pasta `/srv/sites/4clip`, servido pelo `edge-caddy` | Commit na `main` de `4clip/site`; a VPS busca e publica sozinha a cada minuto (timer `4clip-site-sync`; seção 3) |
| Loja de plugins `4clip.io/loja` | Pasta `loja/` do site, mesma VPS | `tools/loja-publicar.py` grava o pacote e o catálogo no clone do site; commit na `main` de `4clip/site` (docs/plugins/LOJA.md, "Loja mínima") |
| `www.4clip.io` | `edge-caddy` | Redireciona para `https://4clip.io` (mesmo arquivo de rotas do site, em `4clip/site`) |
| Conta `conta.4clip.io` (Laravel) | VPS, `/var/www/4clip-conta`, projeto Docker `4clip-conta` | `bash deploy/production/publicar.sh` no clone da conta (leva o `.env` da variável `ENV_FILE`) |
| Caddy global (edge) | VPS, `/srv/edge`, container `edge-caddy` | Cópia do repositório `vps-hinario` + `edge-site` |
| DNS | hPanel da Hostinger | Manual no painel |
| App mobile "4clip" | Celular | Só EAS Build manual; sem publicação em loja de apps |

Repositórios:

| Repositório | Visibilidade | Conteúdo |
|---|---|---|
| `4clip/4clip` | privado | Código do app, workflows de build e release. Local: `/Users/jeidison/studio` |
| `4clip/site` | privado | Fonte do site `4clip.io` e as rotas dele no edge (`deploy/caddy/4clip.caddy`). Local: `/Users/jeidison/Projects/4clip-site` |
| `4clip/downloads` | público | Só o `README.md` e as releases (instaladores, `SHA256SUMS.txt`, `4clip-update.json` e `.sig`) |
| `4clip/conta` | privado | Conta, assinatura e licenças (`conta.4clip.io`). Local: `/Users/jeidison/Projects/4clip-conta` |
| `4clip/.github` | público | Perfil da organização |
| `jeidison/vps-hinario` | privado | Caddy global da VPS, compartilhado com o Meu Hinário. Local: `/Users/jeidison/Projects/vps-hinario` |

Com `4clip/4clip` privado, o código do app não fica mais aberto. O app leva a libobs (GPL): quem
recebe o app e pede o código tem de recebê-lo (por exemplo, um acesso de leitura ou um pacote com o
código da versão que a pessoa tem). O canal para esses pedidos ainda não foi definido (o natural é o `contato@4clip.io`).

VPS: `root@82.112.244.150` (Hostinger, `srv1323974`), acesso com `~/.ssh/id_ed25519`. Ela também
serve o Meu Hinário (`meuhinario.com.br`). Qualquer mudança no edge afeta os dois projetos.

## 2. App desktop

### Como uma versão sai

> Desde que `4clip/4clip` ficou privado, o GitHub Actions dele consome minutos pagos, e a cobrança
> da conta GitHub está bloqueada. Enquanto Settings › Billing da organização não for resolvido, os
> passos 3 a 5 não rodam: nenhum build nem release sai pelo Actions (seção 7).

1. Atualize `VERSION` no `project()` do `CMakeLists.txt` (hoje `0.2.1`) e faça o commit na `main`.
2. Crie e envie a tag:

   ```bash
   git tag vX.Y.Z
   git push origin vX.Y.Z
   ```

3. O `.github/workflows/release.yml` (gatilho `push` de tags `v*`) chama o `build.yml` com
   `secrets: inherit`. Os três sistemas compilam e passam pelos testes e pelo smoke. O job
   `macos` só roda em tag, em `workflow_dispatch` ou com `[mac]` na mensagem do commit; numa tag
   ele sempre roda.
4. O job `release` baixa os artifacts `4clip-*` e cria a release no próprio `4clip/4clip`
   (`gh release create ... --generate-notes --verify-tag`).
5. Com o secret `FOURCLIP_UPDATE_SIGNING_KEY`, ele gera o feed com `tools/make-update-feed.py`,
   assina com `tools/sign-update-feed.sh` e sobe `4clip-update.json` e `4clip-update.json.sig`.
   O script falha se a chave pública do secret não estiver em `src/update/UpdateKeys.cpp`. Sem o
   secret: aviso e release sem feed.
6. A cópia para o público `4clip/downloads` só é automática com o secret
   `PUBLIC_RELEASES_TOKEN`. **Hoje ele não existe**, então a cópia é manual (abaixo).

Pacotes gerados:

| Arquivo | Sistema |
|---|---|
| `4clip-macOS-arm64.dmg` | macOS, Apple Silicon (assinatura ad-hoc, DMG) |
| `4clip-Windows-x64.zip` | Windows x64 (zip portátil, sem navegador) |
| `4clip-Linux-x86_64.AppImage` | Linux x86_64 |

### Secrets do `4clip/4clip`

Conferidos em 26/11/2026 com `gh secret list --repo 4clip/4clip`. Os secrets da organização não
foram conferidos (o token usado não tem `admin:org`).

| Secret | Para quê | Existe? |
|---|---|---|
| `FOURCLIP_UPDATE_SIGNING_KEY` | PEM da chave privada Ed25519 que assina o feed de atualização | Sim (26/11 10:47 UTC) |
| `FOURCLIP_LICENSE_PUBLIC_KEYS` | Chaves públicas das licenças, no formato `id=base64;id2=base64` | Sim (26/11 01:15 UTC) |
| `PUBLIC_RELEASES_TOKEN` | Token para o workflow copiar a release para `4clip/downloads` | **Não** |

O `build.yml` fixa também `FOURCLIP_LICENSE_SERVER_URL=https://conta.4clip.io`. Os dois valores de
licença chegam ao CMake como `-DFOURCLIP_LICENSE_SERVER_URL` e `-DFOURCLIP_LICENSE_PUBLIC_KEYS`.
Sem a chave, o app sai com `App.license.enabled` falso e não confere licença.

> A **0.2.1** (publicada em 26/11/2026, Latest) é a primeira compilada com `FOURCLIP_LICENSE_*`: o
> `build.yml` da tag `v0.2.1` passa a URL e a chave pública, e o secret já existia quando o
> workflow rodou. O binário em si não foi conferido. A **0.2.0** não confere licença (a tag
> `v0.2.0` aponta para `6f70161`, cujo `build.yml` não tem `FOURCLIP_LICENSE_*`).

O Google Drive na nuvem precisa de `FOURCLIP_GOOGLE_CLIENT_ID` e `FOURCLIP_GOOGLE_CLIENT_SECRET`,
que não estão no `build.yml`. O build oficial provavelmente sai com o Drive desligado (precisa
conferir num binário).

### Cópia manual para `4clip/downloads`

Enquanto não houver `PUBLIC_RELEASES_TOKEN`:

```bash
TAG=vX.Y.Z
mkdir -p dist && cd dist
gh release download "$TAG" --repo 4clip/4clip --dir .
shasum -a 256 4clip-* > SHA256SUMS.txt
gh release create "$TAG" ./* --repo 4clip/downloads --title "4clip ${TAG#v}" --notes-file ../notas.md
```

- Leve **os cinco arquivos**: os três pacotes, `4clip-update.json` e `4clip-update.json.sig`.
  Sem o feed, os 4clip instalados não veem a versão nova.
- `SHA256SUMS.txt` não é gerado por nenhum workflow nem script. Na 0.2.0 e na 0.2.1 ele foi feito à mão, com
  o SHA-256 dos três pacotes e dos dois arquivos do feed. O `shasum` acima gera o mesmo formato
  (`<sha256>  <nome>`, uma linha por arquivo).
- A release pública precisa ficar como **Latest**: os links do site e o endereço do feed usam
  `releases/latest/download/...`.
- Escreva as notas à mão em `notas.md`, **fora** de `dist/` (o `./*` sobe tudo o que está em
  `dist/` como arquivo da release). As geradas pelo `--generate-notes` copiam os títulos dos
  commits, e os da 0.2.0 ainda tinham o nome antigo.

### Feed de atualização

- O app procura em
  `https://github.com/4clip/downloads/releases/latest/download/4clip-update.json` (e `.sig`).
  O endereço é fixo em `src/update/UpdateConfig.h`.
- O feed traz versão, canal, data, notas e, para cada pacote (`macos-arm64`, `windows-x64`,
  `linux-x86_64`), nome, URL, tamanho e SHA-256. A assinatura é Ed25519, com `keyId` = 8
  primeiros bytes do SHA-256 da chave pública.
- Chave atual: id `9b307389de2f3321`, em `src/update/UpdateKeys.cpp`, criada em 25/11/2026.
- Geração e troca da chave: [ATUALIZACOES.md](ATUALIZACOES.md). Resumo da troca: acrescente a nova
  pública em `UpdateKeys.cpp` **ao lado** da antiga, publique ao menos uma versão ainda assinada
  com a antiga e só então troque o secret.

### Checklist de release

1. [ ] Actions do `4clip/4clip` rodando (cobrança da organização resolvida; seção 7).
2. [ ] `VERSION` atualizada no `CMakeLists.txt`; `main` com o build verde.
3. [ ] Secrets `FOURCLIP_UPDATE_SIGNING_KEY` e `FOURCLIP_LICENSE_PUBLIC_KEYS` presentes:

   ```bash
   gh secret list --repo 4clip/4clip
   ```

4. [ ] Tag criada e enviada; workflow `release` terminou com sucesso:

   ```bash
   gh run list --repo 4clip/4clip --workflow release.yml -L 5
   ```

5. [ ] Release em `4clip/4clip` com os três pacotes, `4clip-update.json` e `.sig`.
6. [ ] Cópia em `4clip/downloads` com os cinco arquivos e `SHA256SUMS.txt`, marcada como Latest.
7. [ ] Feed público responde com a versão nova:

   ```bash
   curl -sL https://github.com/4clip/downloads/releases/latest/download/4clip-update.json | head -c 400
   curl -sI https://github.com/4clip/downloads/releases/latest/download/4clip-macOS-arm64.dmg | head -3
   ```

8. [ ] Site atualizado com versão e tamanhos novos: commit na `main` de `4clip/site` (seção 3).
9. [ ] Teste rápido: instalar o pacote de um sistema e abrir; num 4clip já instalado, conferir que
       a atualização aparece (a primeira procura é 2 min depois de abrir).
10. [ ] Conferir o login por código e a licença contra `conta.4clip.io` (a 0.2.1 é a primeira
        versão com licença e isso ainda não foi registrado como conferido).

## 3. Site 4clip.io

O site é estático (HTML, CSS e JS, sem build). O Caddy global serve `/srv/sites/4clip` direto. Os
instaladores vêm das releases de `4clip/downloads`.

### Fonte do site

- Repositório **privado** `4clip/site`, clone em `/Users/jeidison/Projects/4clip-site`. É a única
  fonte: `index.html`, `docs.html`, `assets/`, `img/`, `404.html`, `favicon.svg`.
- No mesmo repositório: as rotas do edge (`deploy/caddy/4clip.caddy`), o script de publicação
  (`deploy/sync-site.sh`) e as unidades do systemd (`deploy/4clip-site-sync.{service,timer}`). O
  `README.md` de lá descreve a estrutura e o i18n.
- A pasta `site/` do `studio` e a branch `main` de `4clip/downloads` não são mais fonte de nada.

### Deploy automático

1. Faça commit na `main` de `4clip/site` (direto ou por PR).
2. Na VPS, o timer `4clip-site-sync` roda a cada minuto o `/usr/local/sbin/4clip-site-sync` (uma
   cópia de `deploy/sync-site.sh`; não roda direto do repositório, para um commit não executar nada
   como root).
3. O script busca a `main` de `4clip/site` em `/srv/site-src` com uma chave de deploy **somente
   leitura** (`/root/.ssh/4clip-site-deploy`). Se a revisão mudou e há `index.html`, publica em
   `/srv/sites/4clip` com `rsync --delete`, sem `README.md`, `.nojekyll`, `deploy/` e `.github/`.
4. A revisão publicada fica em `/var/lib/4clip-site/revision`. Uma trava
   (`/var/lock/4clip-site-sync.lock`) evita duas publicações ao mesmo tempo.

Em até um minuto depois do push o site novo está no ar. Não precisa recarregar o Caddy.

> **Ligado desde 26/11/2026, 15:57 UTC.** A organização `4clip` passou a permitir deploy keys, a
> chave pública de `/root/.ssh/4clip-site-deploy` está cadastrada em `4clip/site` (Settings › Deploy
> keys, "VPS 82.112.244.150 (deploy do site, só leitura)", id 171225872, sem escrita) e o
> `4clip-site-sync.timer` está habilitado (`systemctl enable --now`). No teste, um commit na `main`
> foi publicado em cerca de um minuto.

Ao mudar `deploy/sync-site.sh` ou as unidades, reinstale à mão na VPS (o timer não se atualiza
sozinho):

```bash
cd /Users/jeidison/Projects/4clip-site
scp deploy/sync-site.sh root@82.112.244.150:/usr/local/sbin/4clip-site-sync
scp deploy/4clip-site-sync.service deploy/4clip-site-sync.timer root@82.112.244.150:/etc/systemd/system/
ssh root@82.112.244.150 'chmod 755 /usr/local/sbin/4clip-site-sync && systemctl daemon-reload'
```

### Publicação manual (só emergência)

Use apenas se o timer não conseguir publicar (GitHub fora do ar, chave de deploy removida) e o site
precisar mudar já. No dia a dia, o commit na `main` basta. A partir do clone de `4clip/site` na
`main` atualizada, com as mesmas exclusões do script. Veja antes o que vai mudar (o `--delete`
apaga na VPS o que não existe no clone):

```bash
cd /Users/jeidison/Projects/4clip-site
git switch main && git pull
rsync -rlptzv --dry-run --delete \
  --exclude .git --exclude .github --exclude deploy --exclude README.md --exclude .nojekyll \
  ./ root@82.112.244.150:/srv/sites/4clip/
# conferido, rode de novo sem --dry-run
```

- Rode **de dentro do clone** e com a barra em `./`. Da pasta errada, o `--delete` apaga o site.
- Sem `-o` e `-g` (o `-a` os inclui): os arquivos gravados ficam com o dono `root`. Não use
  `--chown`: o `rsync` do macOS (`openrsync`) não aceita essa opção.
- O timer não compara arquivos, só a revisão em `/var/lib/4clip-site/revision`: uma cópia manual
  fica no ar até o próximo commit. Quando o timer voltar a funcionar, force uma publicação da `main`
  com `rm /var/lib/4clip-site/revision && systemctl start 4clip-site-sync.service`.

### Atualizar o conteúdo

1. No clone de `4clip/site`, numa versão nova do app, troque no `index.html` a versão e o tamanho de
   cada pacote, nas linhas `<p class="meta" data-no-i18n>v0.2.1 · .dmg · 140 MB</p>` e nas
   equivalentes do `.zip` e do AppImage.
2. Texto novo precisa de tradução no dicionário `FOURCLIP_EN` do `index.html`. Abra o site com
   `?i18n-debug` e rode `fourclipMissingTranslations()` no console. Em `docs.html`, os dois idiomas
   ficam no próprio HTML.
3. Commit na `main` e push. O resto é o deploy automático acima.

### Conferir o deploy

```bash
ssh root@82.112.244.150 'cat /var/lib/4clip-site/revision; systemctl list-timers 4clip-site-sync.timer'
ssh root@82.112.244.150 'journalctl -u 4clip-site-sync -n 20 --no-pager'
git -C /Users/jeidison/Projects/4clip-site rev-parse origin/main   # deve bater com a revision
```

"Site publicado: <revisão>" no journal é uma publicação; "Sem index.html" quer dizer que a `main`
estava quebrada e nada mudou no ar. Com a `main` igual à revisão publicada, o script sai calado.

Não existe backup dedicado de `/srv/sites/4clip`: a cópia de segurança é o próprio `4clip/site`.

### Cache

Não precisa recarregar o Caddy: ele lê os arquivos a cada requisição. Os cabeçalhos estão em
`deploy/caddy/4clip.caddy` do repositório `4clip/site`:

| Caminho | Cabeçalho | Efeito |
|---|---|---|
| `/` e `*.html` | `Cache-Control: no-cache` | A mudança aparece na hora |
| `/assets/*` e `/img/*` | `public, max-age=86400` | Até 1 dia no navegador; para forçar, troque o nome do arquivo ou acrescente `?v=` no link |
| `/docs` (sem `.html`) | nenhum | O matcher `@html` não cobre esse caminho |
| Página 404 | nenhum (nem HSTS) | `handle_errors` não herda os cabeçalhos do `edge_common` |

### Verificar

```bash
curl -sI https://4clip.io | grep -Ei '^(HTTP|last-modified|content-length|cache-control)'
curl -sI https://www.4clip.io | grep -Ei '^(HTTP|location)'
curl -s -o /dev/null -w '%{http_code}\n' https://4clip.io/docs
curl -sI https://github.com/4clip/downloads/releases/latest/download/4clip-macOS-arm64.dmg | head -3
```

Esperado: `200` no `4clip.io` com o `last-modified` novo, `301` para `https://4clip.io/` no `www`,
`200` em `/docs` e `302` no link de download. Abra também no navegador e clique num download. A
revisão publicada está em "Conferir o deploy", acima.

### Mudar rotas ou cabeçalhos do site

Edite `deploy/caddy/4clip.caddy` no repositório `4clip/site` (o arquivo saiu do `studio`) e faça o
commit. O timer do site **não** mexe no Caddy. O `edge-site` lê o arquivo do disco da VPS, então
copie antes de instalar:

```bash
cd /Users/jeidison/Projects/4clip-site
scp deploy/caddy/4clip.caddy root@82.112.244.150:/tmp/4clip.caddy
ssh root@82.112.244.150 edge-site install 4clip /tmp/4clip.caddy
ssh root@82.112.244.150 'edge-site list; docker logs --tail 50 edge-caddy'
```

Se a validação falhar, o arquivo anterior volta sozinho e o comando sai com erro.

## 4. Conta conta.4clip.io

Laravel 13, PHP 8.5, SQLite. Cadastro, assinatura (Asaas) e licenças do app. Código em
`4clip/conta` (local: `/Users/jeidison/Projects/4clip-conta`). Na VPS: `/var/www/4clip-conta`.
Guia detalhado: `docs/DEPLOY.md` do repositório da conta.

Caminho de uma requisição: Internet → `edge-caddy` → rede Docker `edge` → container `http`
(alias `4clip-conta-http`) → `app:9000` (PHP-FPM). O projeto Docker `4clip-conta`
(`deploy/production/compose.yaml`) tem:

| Serviço | Papel |
|---|---|
| `app` | PHP-FPM 8.5 (imagem `4clip-conta-app:php85-v1`, 512 MB); monta `/etc/4clip-conta` só leitura em `/run/secrets/4clip-conta` |
| `worker` | `php artisan queue:work` (256 MB) |
| `scheduler` | `php artisan schedule:work` (256 MB) |
| `http` | `caddy:2`, publicado só em `127.0.0.1:8091`, redes `internal` e `edge` |

A revisão no ar fica em `storage/app/release-revision.txt`; depois de um deploy ela deve bater com a
`main` do `4clip/conta`.

### Deploy (do Mac, com `publicar.sh`)

O CI do repositório privado `4clip/conta` não roda, por limite de cobrança da conta GitHub (o
workflow `.github/workflows/deploy.yml` existe, mas não está em uso). O deploy sai de um clone na
`main`, limpa e igual a `origin/main`:

```bash
cd /Users/jeidison/Projects/4clip-conta
git switch main && git pull
bash deploy/production/publicar.sh
```

O `publicar.sh` lê o `.env` de produção da variável `ENV_FILE` (environment `production` do
`4clip/conta`) com o `gh`, confere o arquivo, envia o `git archive`, o `install-release.sh` e o
`.env` para o `/tmp` da VPS e roda o instalador como root. Outra VPS ou usuário: `DEPLOY_HOST`,
`DEPLOY_USER` e `DEPLOY_PORT`. Guia completo: `docs/DEPLOY.md` da conta.

Para quando o CI voltar a rodar, o `deploy.yml` (só da `main`, environment `production`) usa a
mesma `ENV_FILE` e precisa dos secrets `DEPLOY_HOST`, `DEPLOY_USER`, `DEPLOY_SSH_KEY`,
`DEPLOY_KNOWN_HOSTS` (e `DEPLOY_PORT`, opcional), da variável `FOURCLIP_CONTA_URL` e de um usuário
`deploy` com sudoers na VPS (regra em `docs/DEPLOY.md` da conta; esse usuário equivale a root).

### O que o deploy faz

`install-release.sh` (como root):

1. Valida a revisão (40 hex) e pega a trava `/var/lock/4clip-conta-deploy.lock` (um deploy por vez).
2. Recusa o deploy se ainda houver restos da instalação com o nome antigo (pastas, projeto Docker
   ou variáveis no `.env`).
3. Confere o `.env` recebido (`APP_KEY`, `APP_ENV=production`, `DB_CONNECTION=sqlite`,
   `FOURCLIP_CONTA_DOMAIN` válido e a chave de licenças: `FOURCLIP_LICENSE_PRIVATE_KEY` em base64
   de uma chave Ed25519, com `FOURCLIP_LICENSE_KEY_ID`), o `edge-site` e a rede `edge`. Recusa um
   `.env` sem chave de licenças. Para conferir um arquivo localmente:
   `bash deploy/production/install-release.sh --check-env arquivo.env`.
4. Entra em manutenção (`php artisan down`). Se os containers não estiverem rodando, esse passo
   é pulado sem erro.
5. Copia `database.sqlite`, o código (`application.tar.gz`) e o `.env` anterior para
   `/var/backups/4clip-conta/release-<UTC>-<rev>/` e grava o `.env` novo (vindo da `ENV_FILE`) em
   `/var/www/4clip-conta/.env`. Essas cópias têm a chave privada de licenças: trate a pasta como
   segredo.
6. Extrai o pacote com conferência de segurança (recusa caminho absoluto, `..`, links, `.git`,
   `.env`, `*.sqlite` e `*.pem`) e apaga arquivos que saíram da release, pelo manifesto
   `.release-source-files`. Nunca apaga `.env`, banco ou storage.
7. Roda `deploy.sh`.
8. Confere se `deploy/caddy/4clip-conta.caddy` tem um bloco para o `FOURCLIP_CONTA_DOMAIN` do
   `.env` e instala as rotas: `edge-site install 4clip-conta deploy/caddy/4clip-conta.caddy`.
9. Grava a revisão, roda `php artisan license:check` (confere a pública contra a esperada em
   `config/fourclip.php`; se não bater, para com o site em manutenção), sai da manutenção
   (`artisan up`), confere `http://127.0.0.1:8091/up` e apaga o tar.

`deploy.sh`:

1. `docker compose build app`, `composer install --no-dev` e build do front (`npm ci && npm run build`).
2. Ajusta dono e permissões (storage, cache e database com 33:33; `.env` como `root:33`, 640).
3. `backup-sqlite.py`: cópia consistente com `integrity_check`, guarda as 30 últimas em
   `storage/app/backups/`.
4. `php artisan migrate --force` e `php artisan optimize`.
5. Recria `app worker scheduler http` e espera o `/up` (200, ou 503 em manutenção).

Se qualquer passo falhar depois do `artisan down`, o site fica **em manutenção** e o `trap ERR` do
`install-release.sh` mostra a pasta da cópia.

Conferir depois:

```bash
curl -s -o /dev/null -w '%{http_code}\n' https://conta.4clip.io/up
ssh root@82.112.244.150 'cat /var/www/4clip-conta/storage/app/release-revision.txt'
ssh root@82.112.244.150 'cd /var/www/4clip-conta/deploy/production && docker compose ps && docker compose logs --tail=100 app worker'
```

### Se o deploy falhar

O `install-release.sh` para no primeiro erro. Se a falha veio antes do passo 4 (conferência do
`.env`, trava, rede `edge`), só aparece a mensagem do erro, nada mudou e o site segue no ar.

Se veio depois do passo 4, a última linha é "Deploy falhou. O 4clip-conta continua em manutenção;
cópia em ..." e as linhas de antes dizem o que quebrou. O site fica em manutenção (`503`). Três
saídas:

1. **Corrigir e rodar de novo** com o mesmo `bash deploy/production/publicar.sh`. Quando a
   publicação falha, o `.env` de `/tmp` e o instalador (`/tmp/4clip-conta-<rev>-install.sh`) já
   foram apagados, então não dá para chamar o instalador de novo à mão; o `publicar.sh` reenvia o
   código, o instalador e o `.env`. A trava é solta quando o script termina. Se a correção foi no
   código, faça o commit e o push na `main` antes; se foi na configuração, edite a `ENV_FILE`.

2. **Voltar à versão anterior:** "Rollback" abaixo.
3. **Sair da manutenção sem terminar o deploy**, só se o erro foi num passo que não mexe no app
   (por exemplo, o `curl` final ou o `edge-site install`, que restaura as rotas anteriores) e o
   `/up` responde:

   ```bash
   ssh root@82.112.244.150 'cd /var/www/4clip-conta/deploy/production && docker compose exec -T app php artisan up'
   curl -s -o /dev/null -w '%{http_code}\n' https://conta.4clip.io/up
   ```

   Nesse caso o `release-revision.txt` pode não estar atualizado: confira antes de confiar nele.

### Migrations

Rodam em **todo** deploy, com `--force`, sempre depois da cópia do `backup-sqlite.py`. Não voltam
sozinhas no rollback: o banco tem de vir da cópia. Antes de publicar uma migration que apaga ou
muda dados, veja se ela pode ser desfeita e teste localmente. Para ver o estado (só leitura):

```bash
ssh root@82.112.244.150 'cd /var/www/4clip-conta/deploy/production && docker compose exec -T -u www-data app php artisan migrate:status'
```

### Manutenção

```bash
ssh root@82.112.244.150
cd /var/www/4clip-conta/deploy/production
docker compose exec -T app php artisan down   # entra em manutenção
docker compose exec -T app php artisan up     # sai da manutenção
```

### Rollback

Não existe script de rollback. Duas saídas:

**A. Restaurar a cópia de um deploy** (volta código e banco):

```bash
ssh root@82.112.244.150
ls -1 /var/backups/4clip-conta/                    # escolha a pasta release-<UTC>-<rev>
B=/var/backups/4clip-conta/release-...             # a pasta escolhida
tar -tzf "$B/application.tar.gz" | head            # confira o conteúdo antes
cd /var/www/4clip-conta/deploy/production
docker compose exec -T app php artisan down        # se ainda não estiver em manutenção
docker compose stop worker scheduler               # ninguém grava no banco durante a troca
cd /var/www/4clip-conta
cp database/database.sqlite /root/database-antes-rollback-$(date -u +%Y%m%dT%H%M%SZ).sqlite
tar -xzf "$B/application.tar.gz" -C /var/www/4clip-conta
cp "$B/database.sqlite" database/database.sqlite
# antes de seguir: apague migrations que a versão nova criou (nota abaixo)
bash deploy/production/deploy.sh
edge-site install 4clip-conta deploy/caddy/4clip-conta.caddy
cd deploy/production && docker compose exec -T app php artisan up
```

> Os comandos de `tar` e `cp` seguem o que o `docs/DEPLOY.md` da conta descreve ("restaurar
> `database.sqlite` e `application.tar.gz`"); confira antes de usar numa emergência. Restaurar o
> banco **apaga** o que foi gravado depois da cópia (contas, licenças, pagamentos); por isso o
> banco atual vai antes para `/root`. O `tar -xzf` não apaga arquivos que a versão nova criou, e o
> manifesto `.release-source-files` restaurado não os conhece, então nenhum deploy os apaga
> sozinho. Se a versão nova criou migrations, apague os arquivos delas
> **antes** do `deploy.sh`; senão o `migrate --force` as aplica de novo no banco restaurado. Compare
> `ls database/migrations` com `tar -tzf "$B/application.tar.gz" | grep migrations`. O `deploy.sh` recria `worker` e
> `scheduler`. A cópia traz o `storage/app/release-revision.txt` daquela época, então a revisão
> mostrada volta a ser a antiga. Se só o código quebrou, pule o `cp` do banco.

**B. Publicar de novo um commit antigo** com o `install-release.sh`. As migrations não são
desfeitas nesse caso. O `publicar.sh` só publica a `main`; para outro commit, siga o
`docs/DEPLOY.md` da conta.

> O `application.tar.gz` não traz o `.env`. A pasta da cópia guarda o `.env` da época em `env`; se a
> configuração também precisa voltar, volte a variável `ENV_FILE`, senão o próximo deploy grava a
> atual por cima.

O backup feito antes da troca de nome de 26/11 está em `/root/backup-renomeia-20261126T105409Z`
(banco, rotas do edge, `.env` e a pasta da chave antiga).

### Variáveis e segredos

O `.env` de produção inteiro fica na **variável** `ENV_FILE` do environment `production` do
`4clip/conta` (Settings › Environments › `production` › Variables). Todo deploy grava esse conteúdo
em `/var/www/4clip-conta/.env` (`root:33`, 640). **Mudança feita direto no `.env` da VPS se perde no
próximo deploy**: edite a variável e publique. Modelo: `deploy/production/env.production.example`.
Só nomes:

| Grupo | Variáveis |
|---|---|
| App | `APP_NAME`, `APP_ENV`, `APP_KEY`, `APP_DEBUG`, `APP_URL`, `APP_LOCALE`, `APP_FALLBACK_LOCALE`, `APP_FAKER_LOCALE`, `APP_MAINTENANCE_DRIVER`, `FOURCLIP_CONTA_DOMAIN`, `BCRYPT_ROUNDS` |
| Logs | `LOG_CHANNEL`, `LOG_STACK`, `LOG_LEVEL` |
| Banco, sessão, fila, cache | `DB_CONNECTION`, `SESSION_DRIVER`, `SESSION_LIFETIME`, `SESSION_ENCRYPT`, `SESSION_SECURE_COOKIE`, `SESSION_COOKIE`, `QUEUE_CONNECTION`, `CACHE_STORE`, `CACHE_PREFIX`, `FILESYSTEM_DISK`, `BROADCAST_CONNECTION` |
| E-mail | `MAIL_MAILER`, `MAIL_SCHEME`, `MAIL_HOST`, `MAIL_PORT`, `MAIL_USERNAME`, `MAIL_PASSWORD`, `MAIL_FROM_ADDRESS`, `MAIL_FROM_NAME` |
| Licenças | `FOURCLIP_LICENSE_PRIVATE_KEY`, `FOURCLIP_LICENSE_KEY_ID` |
| Asaas | `ASAAS_BASE_URL`, `ASAAS_API_KEY`, `ASAAS_WEBHOOK_TOKEN`, `ASAAS_USER_AGENT` |
| Turnstile | `FOURCLIP_TURNSTILE_SITE_KEY`, `FOURCLIP_TURNSTILE_SECRET_KEY` |

Em 26/11/2026 estão preenchidos o SMTP (remetente `contato@4clip.io`), o Asaas de **produção** e o
Turnstile da Cloudflare.

> É uma variável, não um secret (decisão do dono): quem tem leitura no `4clip/conta` vê o conteúdo
> inteiro, inclusive a chave do Asaas, a senha do SMTP, a `APP_KEY` e a chave privada de licenças.
> O conteúdo também aparece nos logs do Actions, se o `deploy.yml` voltar a rodar. Mantenha o
> repositório privado, com poucos colaboradores.

Para ver os nomes sem mostrar valores:

```bash
gh variable get ENV_FILE --env production --repo 4clip/conta | sed -E 's/=.*/=***/'
```

Mudar a configuração: edite a variável (pelo site do GitHub ou
`gh variable set ENV_FILE --env production --repo 4clip/conta < arquivo.env`) e rode o
`publicar.sh`. O deploy grava o `.env` e roda o `optimize` (a config fica em cache em
`bootstrap/cache/config.php`; só reiniciar não basta).

### Chave das licenças

| Item | Valor |
|---|---|
| Privada | `FOURCLIP_LICENSE_PRIVATE_KEY` na `ENV_FILE`: o PEM inteiro em base64, numa linha |
| Id | `2026-11` (`FOURCLIP_LICENSE_KEY_ID`) |
| Pública esperada pelo servidor | `config/fourclip.php` do `4clip/conta` (`public_keys`); o `license:check` do deploy confere |
| Pública, no app | Secret `FOURCLIP_LICENSE_PUBLIC_KEYS` do `4clip/4clip`, formato `2026-11=<base64>` |

- O arquivo `/etc/4clip-conta/license.pem` **saiu da VPS**: a chave agora só vive na `ENV_FILE` (e
  nas cópias do `.env` em `/var/backups/4clip-conta/release-*/`). A pasta `/etc/4clip-conta` continua
  existindo, vazia: o `install-release.sh` a cria e o `compose.yaml` a monta no `app`. O
  `FOURCLIP_LICENSE_PRIVATE_KEY_PATH` é o jeito antigo e é ignorado quando a chave está no `.env`.
- Guarde uma cópia offline (gerenciador de senhas). **Se ela se perder, o servidor não emite mais
  licenças que os apps instalados aceitam.** Quem a tiver emite licenças válidas.
- Ainda **precisa conferir** se a pública gravada no secret do app é a mesma de `config/fourclip.php`.

Conferir se a chave carrega:

```bash
ssh root@82.112.244.150 'cd /var/www/4clip-conta/deploy/production && docker compose exec -T -u www-data app php artisan license:check'
```

Deve mostrar "Chave de licenças 2026-11 carregada" com a pública esperada.

#### Trocar a chave sem quebrar licenças

O app aceita várias chaves públicas (`id=base64;id2=base64`) e escolhe pelo `kid` da licença. O
servidor assina com uma só. A ordem importa (comandos de geração no `docs/DEPLOY.md` da conta, seção
"Chave de licenças"; gere no Mac com o OpenSSL do Homebrew, numa pasta temporária):

1. Gere a nova com **outro id** (exemplo: `2027-05`) e guarde a privada offline.
2. Grave as **duas** públicas no secret do app e publique uma versão (seção 2):

   ```bash
   gh secret set FOURCLIP_LICENSE_PUBLIC_KEYS --repo 4clip/4clip \
     --body '2026-11=<base64 antiga>;2027-05=<base64 nova>'
   ```

3. Acrescente a pública nova em `public_keys` de `config/fourclip.php` na `main` da conta.
4. Espere as igrejas atualizarem. Quem ficar numa versão que só conhece a chave antiga vai recusar
   as licenças novas depois do passo 5.
5. Só então troque `FOURCLIP_LICENSE_PRIVATE_KEY` e `FOURCLIP_LICENSE_KEY_ID` na `ENV_FILE` e rode o
   `publicar.sh`. O `license:check` do deploy confere a chave nova.

   Licenças já emitidas com a antiga continuam valendo até o próprio `exp` (no máximo 30 dias);
   na próxima renovação vêm assinadas com a nova.
6. Numa versão bem depois, tire a pública antiga do secret.

Se a chave privada **vazar** (por exemplo, por alguém com leitura no `4clip/conta`), a troca é
urgente e o passo 4 fica curto: quem não atualizar perde a licença quando a guardada vencer. Avalie
antes de executar.

## 5. Caddy global (edge)

Um único Caddy (`edge-caddy`, imagem `caddy:2.11-alpine`) publica as portas 80 e 443 (e 443/udp)
da VPS e emite os certificados (Let's Encrypt, renovação automática). Serve `4clip.io`,
`www.4clip.io`, `conta.4clip.io` e `meuhinario.com.br`.

| Item | Onde |
|---|---|
| Fonte | `/Users/jeidison/Projects/vps-hinario` (`docker-compose.yml`, `caddy/Caddyfile`, `caddy/snippets/common.caddy`, `bin/edge-site`) |
| Na VPS | `/srv/edge` (**cópia, não é clone git**; hoje idêntica à fonte) |
| Rotas de cada projeto | `/srv/edge/caddy/sites/<projeto>.caddy` (no `.gitignore` do `vps-hinario`; a fonte é o repositório de cada projeto) |
| Comando | `/usr/local/bin/edge-site` → `/srv/edge/bin/edge-site` |
| Arquivos estáticos | `/srv/sites` (montado só leitura no container) |
| Certificados | Volume `edge_caddy-data` |

Não confunda com `/Users/jeidison/Projects/vps-edge`, que é de outro projeto em outra VPS.

### edge-site

Na VPS:

```bash
edge-site list                                 # projetos instalados: 4clip, 4clip-conta, meuhinario
edge-site install <projeto> <arquivo.caddy>    # copia, valida, recarrega; restaura o anterior se falhar
edge-site remove <projeto>                     # apaga o arquivo, valida e recarrega
edge-site reload                               # valida e recarrega a config atual
```

- O nome do projeto precisa casar `^[a-z0-9][a-z0-9-]*$`.
- O caminho do `.caddy` é lido **no disco da VPS**: copie o arquivo para lá antes.
- Usa a trava `/srv/edge/.edge-site.lock` (espera até 120 s).
- O reload não derruba os outros sites.
- `remove` **não** restaura nada se a validação falhar depois de apagar o arquivo.

### Contrato da rede edge

1. Só o `edge-caddy` publica 80/443. Nenhum outro projeto publica essas portas.
2. O serviço HTTP de um projeto entra na rede Docker externa `edge` (subnet `172.30.0.0/24`) com
   alias prefixado pelo nome do projeto (`4clip-conta-http`, `meuhinario-http`). No máximo publica
   uma porta em `127.0.0.1` para conferência (a conta usa `127.0.0.1:8091`).
3. Cada projeto versiona `deploy/caddy/<projeto>.caddy` só com os próprios domínios.
4. Todo bloco de site começa com `import edge_common` (compressão, HSTS, cabeçalhos de segurança,
   log JSON). Proxy usa `import edge_proxy <alias>:80`.
5. O deploy do projeto sobe os containers e **depois** roda `edge-site install`.
6. Nunca edite as rotas de outro projeto nem o `Caddyfile` global para pôr domínios.

### Adicionar um projeto novo

1. Aponte o DNS para `82.112.244.150` **antes** de instalar (seção 6) e espere propagar. Sem isso,
   o Caddy falha ao emitir o certificado e fica tentando de novo.
2. No repositório do projeto, crie `deploy/caddy/<projeto>.caddy`:

   ```caddy
   # serviço dinâmico
   exemplo.4clip.io {
       import edge_common
       import edge_proxy <projeto>-http:80
   }
   ```

   Site estático: `root * /srv/sites/<projeto>` e `file_server`, como em
   `deploy/caddy/4clip.caddy` do repositório `4clip/site`, com os arquivos publicados antes em
   `/srv/sites/<projeto>`.

3. Serviço dinâmico: no compose do projeto, ligue o container HTTP à rede `edge` com o alias e
   não publique 80/443:

   ```yaml
   services:
     http:
       networks:
         default: {}
         edge:
           aliases: [<projeto>-http]
   networks:
     edge:
       external: true
   ```

4. Suba os containers e instale as rotas:

   ```bash
   scp deploy/caddy/<projeto>.caddy root@82.112.244.150:/tmp/<projeto>.caddy
   ssh root@82.112.244.150 edge-site install <projeto> /tmp/<projeto>.caddy
   ```

5. Confira:

   ```bash
   ssh root@82.112.244.150 'edge-site list; docker logs --tail 50 edge-caddy | grep <dominio>'
   curl -sI https://<dominio>
   ```

6. Atualize a tabela do README do `vps-hinario` e copie o README para `/srv/edge`.

### Remover um projeto

```bash
ssh root@82.112.244.150 edge-site remove <projeto>
```

Remova a rota **antes** de derrubar os containers; na ordem inversa, o edge responde 502. Depois,
se for o caso, rode `docker compose down` no diretório do projeto, apague `/srv/sites/<projeto>`,
tire o DNS no hPanel e atualize o README do `vps-hinario`.

### Atualizar o próprio edge

`/srv/edge` não é clone git e não existe script de sincronização. Copie a versão nova do
`vps-hinario`, sempre simulando antes:

```bash
cd /Users/jeidison/Projects/vps-hinario
rsync -rlptzv --dry-run --exclude .git --exclude caddy/sites/ ./ root@82.112.244.150:/srv/edge/
rsync -rlptz --exclude .git --exclude caddy/sites/ ./ root@82.112.244.150:/srv/edge/
```

- Sem `-o` e `-g` (o `-a` os inclui), os arquivos que o `rsync` grava ficam com o dono `root` (os
  que não mudaram mantêm o dono atual). Hoje os de `/srv/edge`
  estão com o dono `501:staff` do Mac, sinal de uma cópia anterior com `-a`.

- Mudança só no `Caddyfile` ou nos snippets: `ssh root@82.112.244.150 edge-site reload`.
- Mudança no compose ou na imagem: `ssh root@82.112.244.150 'cd /srv/edge && docker compose up -d'`.
  Isso recria o container e derruba por alguns segundos o site, a conta e o Meu Hinário.
- O `--exclude caddy/sites/` evita sobrescrever as rotas instaladas pelos projetos.

## 6. DNS (hPanel da Hostinger)

Os registros de `4clip.io` ficam no hPanel da Hostinger. Situação em 26/11/2026 (conferida com
`dig`):

| Nome | Tipo | Valor |
|---|---|---|
| `4clip.io` | A | `82.112.244.150` |
| `www.4clip.io` | CNAME | `4clip.io.` |
| `conta.4clip.io` | A | `82.112.244.150` |

- Não há AAAA nem CAA.
- Subdomínio novo: crie um A para `82.112.244.150` (ou CNAME para `4clip.io`) **antes** de
  instalar as rotas no edge.
- Conferir de fora:

  ```bash
  dig +short 4clip.io A
  dig +short www.4clip.io CNAME
  dig +short conta.4clip.io A
  ```

## 7. O que falta configurar

Já resolvido em 26/11/2026 (fica aqui para quem lia a versão anterior deste documento): SMTP
(`contato@4clip.io`), Asaas em produção e Turnstile estão na `ENV_FILE` da conta; a chave de
licenças saiu do `.pem` da VPS para a `ENV_FILE`; o site ganhou repositório próprio (`4clip/site`).

### Cobrança do GitHub (Actions)

`4clip/4clip` e `4clip/conta` são privados, então o Actions deles consome minutos pagos, e a
cobrança da conta GitHub está bloqueada. Consequências:

- Nenhum build nem release do app sai pelo `build.yml`/`release.yml` até o dono resolver
  Settings › Billing da organização `4clip`. A próxima versão depende disso.
- O deploy da conta segue pelo `publicar.sh` (seção 4), que não usa o Actions.
- O site não usa o Actions: quem publica é o timer da VPS (seção 3).

Conferir se voltou a rodar: `gh run list --repo 4clip/4clip -L 5`.

### Código-fonte (GPL)

Com `4clip/4clip` privado, quem recebe o app e pede o código da libobs e do 4clip tem de recebê-lo.
Falta definir como entregar (acesso de leitura, pacote por versão) e por onde chegam os pedidos (o natural é o
`contato@4clip.io`).

### Notarização e assinatura de código

- **macOS:** só assinatura ad-hoc, sem Developer ID nem notarização. Na primeira abertura a pessoa
  precisa liberar à mão ([INSTALAR-MACOS.md](INSTALAR-MACOS.md)). Notarizar exige o Apple Developer
  Program pago. O atualizador não sofre com isso, porque o arquivo baixado pelo próprio app não
  ganha quarentena.
- **Windows:** só zip portátil, sem instalador e sem assinatura de código (o SmartScreen avisa).

### Outros pontos

- `PUBLIC_RELEASES_TOKEN` não existe: a cópia para `4clip/downloads` e o `SHA256SUMS.txt` são
  manuais (seção 2).
- Deploy da conta pelo Actions parado (cobrança); deploy pelo `publicar.sh` (seção 4).
- A `ENV_FILE` é variável, não secret: a chave privada de licenças e as senhas ficam visíveis para
  quem lê o `4clip/conta` (seção 4).
- Sem backup periódico do banco da conta nem cópia fora da VPS: veja
  [MONITORAMENTO.md](MONITORAMENTO.md).
- Página 404 e redirect do `www` sem HSTS; `/docs` sem `Cache-Control` (seção 3).
- Google Drive provavelmente desligado no build oficial (seção 2).
- App mobile sem publicação em loja; só EAS Build manual (perfis em `mobile/eas.json`).
- A pasta `site/` do `studio` (não versionada) é uma cópia antiga do site; a fonte é `4clip/site`.
