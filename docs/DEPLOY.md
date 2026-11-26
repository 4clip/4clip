# Deploy do 4clip

Como publicar cada peça do 4clip: o app desktop, o site 4clip.io, a conta conta.4clip.io e as
rotas do Caddy global da VPS. Situação conferida em 26/11/2026.

Outros documentos:

- [COMO-FUNCIONA.md](COMO-FUNCIONA.md): o que é cada peça e como elas conversam.
- [MONITORAMENTO.md](MONITORAMENTO.md): como saber se está tudo no ar, logs, backups e alertas.
- [BUILD.md](BUILD.md): build e empacotamento do app em cada sistema.
- [ATUALIZACOES.md](ATUALIZACOES.md): feed de atualização e chave de assinatura.
- [LICENCA-DESENHO.md](LICENCA-DESENHO.md): desenho da assinatura e da licença.
- No repositório `4clip/conta`: `docs/DEPLOY.md` (deploy da conta) e `docs/ASSINATURA.md`
  (Asaas e chave das licenças).

> Nunca coloque senhas, tokens ou chaves privadas neste documento, em commits ou em issues.
> Aqui só aparecem os **nomes** das variáveis e dos secrets.

## 1. Visão rápida

| Peça | Onde roda | Como publica |
|---|---|---|
| App desktop (macOS, Windows, Linux) | Computador da igreja | Tag `vX.Y.Z` no `4clip/4clip` → workflow `release` → cópia (hoje manual) para `4clip/downloads` |
| Feed de atualização (`4clip-update.json` + `.sig`) | Release pública de `4clip/downloads` | Gerado e assinado pelo workflow `release`; vai junto na cópia pública |
| Site `4clip.io` | VPS, pasta `/srv/sites/4clip`, servido pelo `edge-caddy` | `rsync` manual a partir de `studio/site` |
| `www.4clip.io` | `edge-caddy` | Redireciona para `https://4clip.io` (mesmo arquivo de rotas do site) |
| Conta `conta.4clip.io` (Laravel) | VPS, `/var/www/4clip-conta`, projeto Docker `4clip-conta` | `install-release.sh` manual como root |
| Caddy global (edge) | VPS, `/srv/edge`, container `edge-caddy` | Cópia do repositório `vps-hinario` + `edge-site` |
| DNS | hPanel da Hostinger | Manual no painel |
| App mobile "4clip Remoto" | Celular | Só EAS Build manual; sem publicação em loja |

Repositórios:

| Repositório | Visibilidade | Conteúdo |
|---|---|---|
| `4clip/4clip` | público | Código do app, workflows de build e release |
| `4clip/downloads` | público | Releases com os instaladores; branch `main` com uma versão **atrasada** do site |
| `4clip/conta` | privado | Conta, assinatura e licenças (`conta.4clip.io`). Local: `/Users/jeidison/Projects/4clip-conta` |
| `4clip/.github` | público | Perfil da organização |
| `jeidison/vps-hinario` | privado | Caddy global da VPS, compartilhado com o Meu Hinário. Local: `/Users/jeidison/Projects/vps-hinario` |

VPS: `root@82.112.244.150` (Hostinger, `srv1323974`), acesso com `~/.ssh/id_ed25519`. Ela também
serve o Meu Hinário (`meuhinario.com.br`). Qualquer mudança no edge afeta os dois projetos.

## 2. App desktop

### Como uma versão sai

1. Atualize `VERSION` no `project()` do `CMakeLists.txt` (hoje `0.2.0`) e faça o commit na `main`.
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

> A **0.2.0** publicada não confere licença: a tag saiu antes de o `build.yml` receber
> `FOURCLIP_LICENSE_*` e antes de o secret existir. A primeira versão com licença será a próxima
> tag. (A tag `v0.2.0` aponta para `6f70161`, cujo `build.yml` não tem `FOURCLIP_LICENSE_*`; o
> binário em si não foi conferido.)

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
- `SHA256SUMS.txt` não é gerado por nenhum workflow nem script. Na 0.2.0 ele foi feito à mão, com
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

1. [ ] Secret `FOURCLIP_UPDATE_SIGNING_KEY` presente (`gh secret list --repo 4clip/4clip`).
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

8. [ ] Site atualizado com versão e tamanhos novos (seção 3).
9. [ ] Teste rápido: instalar o pacote de um sistema e abrir; num 4clip já instalado, conferir que
       a atualização aparece (a primeira procura é 2 min depois de abrir).
10. [ ] Na primeira versão com licença: conferir o login por código e a licença contra
        `conta.4clip.io`. Depende do SMTP (seção 7).

## 3. Site 4clip.io

O site é estático (HTML, CSS e JS, sem build). O Caddy global serve `/srv/sites/4clip` direto. Os
instaladores vêm das releases de `4clip/downloads`.

### Fonte do site

- O que está no ar saiu de `/Users/jeidison/studio/site/` (conferido em 26/11: idêntico byte a
  byte, fora `README.md` e `.nojekyll`). **Essa pasta ainda não está no git.**
- [BUILD.md](BUILD.md) e o `README.md` do site citam a branch `main` de `4clip/downloads` como
  fonte, mas ela está atrasada (último commit `8d52023`, de 25/11).
- Falta decidir a fonte única e versionar. Até lá, publique a partir de `studio/site`.

### Atualizar

1. Edite os arquivos em `/Users/jeidison/studio/site/`. Numa versão nova do app, troque no
   `index.html` a versão e o tamanho de cada pacote, nas linhas
   `<p class="meta" data-no-i18n>v0.2.0 · .dmg · 139 MB</p>` e nas equivalentes do `.zip` e do
   AppImage.
2. Texto novo precisa de tradução no dicionário `FOURCLIP_EN` do `index.html`. Abra o site com
   `?i18n-debug` e rode `fourclipMissingTranslations()` no console. Em `docs.html`, os dois idiomas
   ficam no próprio HTML.
3. Veja primeiro o que vai mudar. O `--delete` apaga na VPS o que não existe na pasta local:

   ```bash
   cd /Users/jeidison/studio/site
   rsync -azv --dry-run --delete \
     --exclude README.md --exclude .nojekyll --exclude CNAME --exclude .git \
     ./ root@82.112.244.150:/srv/sites/4clip/
   ```

4. Publique:

   ```bash
   cd /Users/jeidison/studio/site
   rsync -rlptz --delete \
     --exclude README.md --exclude .nojekyll --exclude CNAME --exclude .git \
     ./ root@82.112.244.150:/srv/sites/4clip/
   ```

   - Rode **de dentro de `site/`** e com a barra em `./`. Da pasta errada, o `--delete` apaga o site.
   - O `-rlptz` é o `-az` sem `-o` e `-g`: os arquivos que o `rsync` grava ficam com o dono de
     quem recebe (`root`), e não com o `501:staff` do Mac, como estão hoje (os que não mudaram
     mantêm o dono atual). Não use `--chown`: o `rsync` do
     macOS (`openrsync`) não aceita essa opção.
   - Se a chave SSH não for a padrão, acrescente `-e "ssh -i ~/.ssh/id_ed25519"`.

5. Versione a mudança assim que houver uma fonte decidida.

Não há script de publicação nem CI, e não existe backup dedicado de `/srv/sites/4clip`.

### Cache

Não precisa recarregar o Caddy: ele lê os arquivos a cada requisição. Os cabeçalhos estão em
[deploy/caddy/4clip.caddy](../deploy/caddy/4clip.caddy):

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
`200` em `/docs` e `302` no link de download. Abra também no navegador e clique num download.

### Mudar rotas ou cabeçalhos do site

Edite `deploy/caddy/4clip.caddy` no `studio`. O `edge-site` lê o arquivo do disco da VPS, então
copie antes de instalar:

```bash
cd /Users/jeidison/studio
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

Revisão no ar em 26/11/2026: `642ac52` (em `storage/app/release-revision.txt`), igual à
`main` do GitHub (merge do PR #1 do `4clip/conta`).

### Deploy (manual, como root)

O CI do repositório privado `4clip/conta` não roda, por limite de cobrança da conta GitHub. O
workflow `.github/workflows/deploy.yml` existe, mas não está em uso. O deploy é manual, a partir de
um clone na `main`, com a árvore limpa no commit que vai ao ar:

```bash
cd /Users/jeidison/Projects/4clip-conta
git switch main && git pull
rev=$(git rev-parse HEAD)
git archive --format=tar.gz -o /tmp/4clip-conta-$rev.tar.gz HEAD
scp /tmp/4clip-conta-$rev.tar.gz deploy/production/install-release.sh root@82.112.244.150:/tmp/
ssh root@82.112.244.150 "bash /tmp/install-release.sh /tmp/4clip-conta-$rev.tar.gz $rev"
```

Para quando o CI voltar a rodar, o `deploy.yml` (só da `main`, environment `production`) precisa
dos secrets `DEPLOY_HOST`, `DEPLOY_USER`, `DEPLOY_SSH_KEY`, `DEPLOY_KNOWN_HOSTS` (e `DEPLOY_PORT`,
opcional, padrão 22), da variável `FOURCLIP_CONTA_URL` e de um usuário `deploy` com sudoers na VPS
(regra em `docs/DEPLOY.md` da conta). Em 26/11 nada disso existia: nem o usuário `deploy` na VPS
nem o environment `production` no `4clip/conta` (e, portanto, nem os secrets dele).

### O que o deploy faz

`install-release.sh` (como root):

1. Valida a revisão (40 hex) e pega a trava `/var/lock/4clip-conta-deploy.lock` (um deploy por vez).
2. Recusa o deploy se ainda houver restos da instalação com o nome antigo (pastas, projeto Docker
   ou variáveis no `.env`).
3. Confere o `.env` (`FOURCLIP_LICENSE_PRIVATE_KEY_PATH` preenchido, `FOURCLIP_CONTA_DOMAIN`
   válido, `APP_ENV=production`, `DB_CONNECTION=sqlite`), o `edge-site` e a rede `edge`. Se existe
   `/etc/4clip-conta/license.pem`, exige `FOURCLIP_LICENSE_KEY_ID`; sem a chave, só avisa
   ("licenças desligadas").
4. Entra em manutenção (`php artisan down`). Se os containers não estiverem rodando, esse passo
   é pulado sem erro.
5. Copia `database.sqlite` e o código (`application.tar.gz`) para
   `/var/backups/4clip-conta/release-<UTC>-<rev>/`.
6. Extrai o pacote com conferência de segurança (recusa caminho absoluto, `..`, links, `.git`,
   `.env`, `*.sqlite` e `*.pem`) e apaga arquivos que saíram da release, pelo manifesto
   `.release-source-files`. Nunca apaga `.env`, banco ou storage.
7. Roda `deploy.sh`.
8. Confere se `deploy/caddy/4clip-conta.caddy` tem um bloco para o `FOURCLIP_CONTA_DOMAIN` do
   `.env` e instala as rotas: `edge-site install 4clip-conta deploy/caddy/4clip-conta.caddy`.
9. Grava a revisão, roda `php artisan license:check` (se há chave), sai da manutenção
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

1. **Corrigir e rodar de novo.** O tar só é apagado no fim de um deploy que deu certo, então ele
   continua em `/tmp` e o mesmo comando serve. A trava é solta quando o script termina.

   ```bash
   # $rev é a mesma revisão do deploy (git rev-parse HEAD no clone da conta)
   ssh root@82.112.244.150 "bash /tmp/install-release.sh /tmp/4clip-conta-$rev.tar.gz $rev"
   ```

   Se a correção foi no código, gere um tar novo e publique pela seção "Deploy" acima.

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
desfeitas nesse caso.

O backup feito antes da troca de nome de 26/11 está em `/root/backup-renomeia-20261126T105409Z`
(banco, rotas do edge, `.env` e a pasta da chave antiga).

### Variáveis e segredos

Ficam em `/var/www/4clip-conta/.env` (modelo: `deploy/production/env.production.example`). Só nomes:

| Grupo | Variáveis |
|---|---|
| App | `APP_NAME`, `APP_ENV`, `APP_KEY`, `APP_DEBUG`, `APP_URL`, `APP_LOCALE`, `APP_FALLBACK_LOCALE`, `APP_FAKER_LOCALE`, `APP_MAINTENANCE_DRIVER`, `FOURCLIP_CONTA_DOMAIN`, `BCRYPT_ROUNDS` |
| Logs | `LOG_CHANNEL`, `LOG_STACK`, `LOG_LEVEL` |
| Banco, sessão, fila, cache | `DB_CONNECTION`, `SESSION_DRIVER`, `SESSION_LIFETIME`, `SESSION_ENCRYPT`, `SESSION_SECURE_COOKIE`, `SESSION_COOKIE`, `QUEUE_CONNECTION`, `CACHE_STORE`, `CACHE_PREFIX`, `FILESYSTEM_DISK`, `BROADCAST_CONNECTION` |
| E-mail | `MAIL_MAILER`, `MAIL_SCHEME`, `MAIL_HOST`, `MAIL_PORT`, `MAIL_USERNAME`, `MAIL_PASSWORD`, `MAIL_FROM_ADDRESS`, `MAIL_FROM_NAME` |
| Licenças | `FOURCLIP_LICENSE_PRIVATE_KEY_PATH`, `FOURCLIP_LICENSE_KEY_ID` |
| Asaas | `ASAAS_BASE_URL`, `ASAAS_API_KEY`, `ASAAS_WEBHOOK_TOKEN`, `ASAAS_USER_AGENT` |

Vazios em 26/11: `MAIL_HOST`, `MAIL_USERNAME`, `MAIL_PASSWORD`, `ASAAS_API_KEY` e
`ASAAS_WEBHOOK_TOKEN` (seção 7).

Para listar sem mostrar valores:

```bash
ssh root@82.112.244.150 "sed -E 's/(=).*/=***/' /var/www/4clip-conta/.env"
```

A config fica em cache (`bootstrap/cache/config.php`). **Depois de editar o `.env`:**

```bash
ssh root@82.112.244.150
cd /var/www/4clip-conta/deploy/production
docker compose run --rm -T --no-deps -u www-data app php artisan optimize
docker compose restart app worker scheduler
```

### Chave das licenças

| Item | Valor |
|---|---|
| Privada, na VPS | `/etc/4clip-conta/license.pem` (`root:www-data`, 640; pasta `/etc/4clip-conta` 750) |
| Dentro do container | `/run/secrets/4clip-conta/license.pem` (`FOURCLIP_LICENSE_PRIVATE_KEY_PATH`) |
| Id | `2026-11` (`FOURCLIP_LICENSE_KEY_ID`) |
| Pública, no app | Secret `FOURCLIP_LICENSE_PUBLIC_KEYS` do `4clip/4clip`, formato `2026-11=<base64>` |

Em 26/11, `php artisan license:check` respondeu "Chave de licenças 2026-11 carregada". Ainda
**precisa conferir** se a pública gravada no secret do app é a mesma da chave do servidor.

A privada foi gerada na própria VPS (26/11/2026 01:14) e nunca deve sair dela, exceto para uma
cópia offline segura. **Se ela se perder, o servidor não emite mais licenças que os apps
instalados aceitam.**

Criação (já feita; fica como referência):

```bash
openssl genpkey -algorithm ed25519 -out /etc/4clip-conta/license.pem
chown root:33 /etc/4clip-conta/license.pem
chmod 640 /etc/4clip-conta/license.pem
openssl pkey -in /etc/4clip-conta/license.pem -pubout -outform DER | tail -c 32 | base64
```

Conferir se a chave carrega:

```bash
ssh root@82.112.244.150 'cd /var/www/4clip-conta/deploy/production && docker compose exec -T -u www-data app php artisan license:check'
```

#### Trocar a chave sem quebrar licenças

O app aceita várias chaves públicas (`id=base64;id2=base64`) e escolhe pelo `kid` da licença. O
servidor assina com uma só. A ordem importa:

1. Na VPS, gere a nova com **outro id** e outro arquivo (exemplo de id: `2027-05`):

   ```bash
   openssl genpkey -algorithm ed25519 -out /etc/4clip-conta/license-2027-05.pem
   chown root:33 /etc/4clip-conta/license-2027-05.pem
   chmod 640 /etc/4clip-conta/license-2027-05.pem
   openssl pkey -in /etc/4clip-conta/license-2027-05.pem -pubout -outform DER | tail -c 32 | base64
   ```

2. Grave as **duas** públicas no secret do app e publique uma versão (seção 2):

   ```bash
   gh secret set FOURCLIP_LICENSE_PUBLIC_KEYS --repo 4clip/4clip \
     --body '2026-11=<base64 antiga>;2027-05=<base64 nova>'
   ```

3. Espere as igrejas atualizarem para essa versão. Quem ficar numa versão que só conhece a chave
   antiga vai recusar as licenças novas depois do passo 4.
4. Só então troque o servidor no `.env` e recarregue a config:

   ```bash
   # em /var/www/4clip-conta/.env:
   #   FOURCLIP_LICENSE_PRIVATE_KEY_PATH=/run/secrets/4clip-conta/license-2027-05.pem
   #   FOURCLIP_LICENSE_KEY_ID=2027-05
   cd /var/www/4clip-conta/deploy/production
   docker compose run --rm -T --no-deps -u www-data app php artisan optimize
   docker compose restart app worker scheduler
   docker compose exec -T -u www-data app php artisan license:check
   ```

   Licenças já emitidas com a antiga continuam valendo até o próprio `exp` (no máximo 30 dias);
   na próxima renovação vêm assinadas com a nova.
5. Numa versão bem depois, tire a pública antiga do secret.

> O `install-release.sh` só olha o arquivo `/etc/4clip-conta/license.pem` para decidir se exige
> `FOURCLIP_LICENSE_KEY_ID` e se roda o `license:check`. Com a chave nova em outro arquivo, o
> deploy continua passando enquanto `license.pem` existir (o `.env` só precisa ter o caminho
> preenchido); se `license.pem` for apagado, o deploy só avisa "licenças desligadas" e deixa de
> conferir a chave nova. Rode o `license:check` à mão depois de cada deploy nesse caso.

Se a chave privada **vazar**, a troca é urgente e o passo 3 fica curto: quem não atualizar perde a
licença quando a guardada vencer. Avalie antes de executar.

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
   [deploy/caddy/4clip.caddy](../deploy/caddy/4clip.caddy), com os arquivos publicados antes em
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

### Asaas (cobrança)

Hoje `ASAAS_API_KEY` e `ASAAS_WEBHOOK_TOKEN` estão vazios e `ASAAS_BASE_URL` aponta para o
sandbox (`https://api-sandbox.asaas.com/v3`). Assinar falha com "Configure ASAAS_API_KEY." e o
webhook responde 401 a tudo.

1. Criar a conta PJ e a conta de sandbox.
2. Gerar a chave da API (sandbox começa com `$aact_hmlg_`, produção com `$aact_prod_`) e pôr em
   `ASAAS_API_KEY`.
3. Criar o webhook em `https://conta.4clip.io/api/webhooks/asaas`, com envio sequencial e um token
   aleatório, que vai também em `ASAAS_WEBHOOK_TOKEN`:

   ```bash
   openssl rand -hex 24
   ```

   Eventos: `PAYMENT_CONFIRMED`, `PAYMENT_RECEIVED`, `PAYMENT_OVERDUE`, `PAYMENT_REFUNDED`,
   `PAYMENT_CHARGEBACK_REQUESTED`, `SUBSCRIPTION_DELETED`, `SUBSCRIPTION_INACTIVATED`.
4. Habilitar o Pix Automático.
5. Testar no sandbox (passos em `docs/ASSINATURA.md` do `4clip/conta`).
6. Na ida para produção: `ASAAS_BASE_URL=https://api.asaas.com/v3` e a chave de produção.
7. Rodar `optimize` e reiniciar (seção 4, "Variáveis e segredos").

### SMTP (e-mail)

Hoje `MAIL_MAILER=log`, e `MAIL_HOST`, `MAIL_USERNAME` e `MAIL_PASSWORD` estão vazios. **Isso
bloqueia o uso:** a conta exige e-mail confirmado para entrar em `/assinatura` e `/dispositivo`, e
o link de confirmação só vai para o log. Quem se cadastra não consegue confirmar o e-mail nem
logar o app.

Preencher `MAIL_MAILER=smtp`, `MAIL_HOST`, `MAIL_PORT`, `MAIL_USERNAME` e `MAIL_PASSWORD`
(`MAIL_FROM_ADDRESS` já tem valor), depois rodar `optimize` e reiniciar. Teste com um cadastro de
verdade e com a redefinição de senha.

### Notarização e assinatura de código

- **macOS:** só assinatura ad-hoc, sem Developer ID nem notarização. Na primeira abertura a pessoa
  precisa liberar à mão ([INSTALAR-MACOS.md](INSTALAR-MACOS.md)). Notarizar exige o Apple Developer
  Program pago. O atualizador não sofre com isso, porque o arquivo baixado pelo próprio app não
  ganha quarentena.
- **Windows:** só zip portátil, sem instalador e sem assinatura de código (o SmartScreen avisa).

### Outros pontos

- `PUBLIC_RELEASES_TOKEN` não existe: a cópia para `4clip/downloads` e o `SHA256SUMS.txt` são
  manuais (seção 2).
- Fonte do site sem versionamento e sem script de publicação (seção 3).
- Deploy da conta pelo Actions parado (limite de cobrança); deploy manual (seção 4).
- Sem backup periódico do banco da conta nem cópia fora da VPS: veja
  [MONITORAMENTO.md](MONITORAMENTO.md).
- Página 404 e redirect do `www` sem HSTS; `/docs` sem `Cache-Control` (seção 3).
- Google Drive provavelmente desligado no build oficial (seção 2).
- App mobile sem publicação em loja; só EAS Build manual (perfis em `mobile/eas.json`).
- O `README.md` e o nome de um passo do `release.yml` ("Release no repositório privado") ainda
  chamam `4clip/4clip` de privado; hoje ele é público.
