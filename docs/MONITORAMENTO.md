# Monitoramento e operação

Como saber se o 4clip está no ar, onde olhar quando algo quebra e o que ainda falta.
Estado conferido na VPS em 26/11/2026, por volta de 11:00 UTC. Atualizado no mesmo dia com o
deploy automático do site (`4clip/site`), a conta configurada pela `ENV_FILE` e os repositórios
privados.

Documentos irmãos:

- [DEPLOY.md](DEPLOY.md): como publicar o app, o site e a conta.
- [COMO-FUNCIONA.md](COMO-FUNCIONA.md): visão geral do projeto e de cada peça.
- [BUILD.md](BUILD.md), [ATUALIZACOES.md](ATUALIZACOES.md) e [LICENCA-DESENHO.md](LICENCA-DESENHO.md): detalhes do app.
- No repositório `4clip/conta`: `docs/DEPLOY.md` e `docs/ASSINATURA.md`.
- No repositório `4clip/site`: `README.md` (fonte e deploy automático do site).

> **Leia primeiro a seção [Lacunas atuais](#lacunas-atuais).** Hoje não existe alerta nenhum.
> Tudo o que está aqui é checagem feita à mão. Se ninguém olhar, uma queda só aparece quando
> alguém tenta usar.

## O que existe e onde roda

Tudo roda numa VPS só da Hostinger (`srv1323974`, 82.112.244.150, Ubuntu 26.04).
A mesma máquina serve o Meu Hinário. Mexer no `edge-caddy` afeta todos os sites.

| Serviço | Endereço | Onde roda | Como checar |
|---|---|---|---|
| Site | https://4clip.io | Arquivos em `/srv/sites/4clip`, servidos pelo `edge-caddy`; publicados pelo timer `4clip-site-sync` a partir de `4clip/site` | Sem endpoint de saúde. `curl` na página inicial (200) e revisão em `/var/lib/4clip-site/revision` |
| www | https://www.4clip.io | `edge-caddy` | `curl` espera 301 para `https://4clip.io/` |
| Conta | https://conta.4clip.io | `/var/www/4clip-conta`, projeto Docker `4clip-conta` | `/up` do Laravel (200) |
| Meu Hinário | https://meuhinario.com.br | `/var/www/meuhinario`, containers `meuhinario-staging-*` | `/` (200). Não existe `/up` (dá 404) |
| Edge (Caddy global) | portas 80 e 443 | `/srv/edge`, container `edge-caddy` | Healthcheck do Docker na API admin |
| Downloads e feed | `github.com/4clip/downloads/releases` | GitHub | `curl` no feed |

Portas abertas para fora: 22 (SSH), 80 e 443 (TCP, e 443 também UDP). A conta também responde
em `127.0.0.1:8091` e o Meu Hinário em `127.0.0.1:8080`, só de dentro da VPS.

## Acesso

```bash
ssh -i ~/.ssh/id_ed25519 root@82.112.244.150
```

Os comandos das seções de checagem só leem. Os que mudam algo estão marcados com
**(muda o estado)** nos roteiros de incidente.

## Checagens

### De fora (do seu computador)

```bash
# Códigos esperados: 200, 301, 200, 200
curl -s -o /dev/null -w '4clip.io %{http_code} %{time_total}s\n' https://4clip.io/
curl -s -o /dev/null -w 'www %{http_code}\n'                   https://www.4clip.io/
curl -s -o /dev/null -w 'conta /up %{http_code}\n'             https://conta.4clip.io/up
curl -s -o /dev/null -w 'meuhinario %{http_code}\n'            https://meuhinario.com.br/

# Feed de atualização do app (versão publicada; hoje 0.2.1)
curl -sL https://github.com/4clip/downloads/releases/latest/download/4clip-update.json | head -c 300

# DNS: todos devem dar 82.112.244.150 (www é CNAME de 4clip.io)
dig +short 4clip.io www.4clip.io conta.4clip.io
```

`https://conta.4clip.io/` (sem `/up`) responde 302. É normal: `/` redireciona para `/assinatura`.

### Máquina

```bash
uptime; df -h /; free -m
docker system df
journalctl --disk-usage
systemctl --failed
ls /var/run/reboot-required 2>/dev/null && cat /var/run/reboot-required.pkgs
sar -u; sar -r          # histórico de CPU e memória (o sysstat coleta a cada 10 min)
```

Referência de 26/11/2026:

| Item | Valor |
|---|---|
| Disco `/` | 193G, 21G usados (11%) |
| Memória | 16 GB, ~14,6 GB disponíveis, **sem swap** |
| Load | ~0,5 |
| Docker | imagens 13,8 GB (~10,3 GB recuperáveis), build cache 9,1 GB (~3,6 GB recuperáveis) |
| Journal | ~190 MB |
| Reboot | **pendente** (`/var/run/reboot-required` existe) |

### Containers e restart policy

```bash
docker ps --format '{{.Names}}\t{{.Status}}'
docker inspect -f '{{.Name}} {{.HostConfig.RestartPolicy.Name}} restarts={{.RestartCount}} oom={{.State.OOMKilled}} health={{if .State.Health}}{{.State.Health.Status}}{{else}}none{{end}}' $(docker ps -q)
```

O que esperar (11 containers em 26/11/2026):

| Container | Restart | Healthcheck | Projeto compose |
|---|---|---|---|
| `edge-caddy` | unless-stopped | sim, deve estar `healthy` | `/srv/edge` |
| `4clip-conta-app-1`, `-worker-1`, `-scheduler-1`, `-http-1` | unless-stopped | nenhum | `/var/www/4clip-conta/deploy/production` |
| `meuhinario-staging-*` (caddy, app, ssr, lyrics-browser, search, gotenberg) | unless-stopped | nenhum | `/var/www/meuhinario/deploy/staging` (o gotenberg ainda tem o rótulo de uma pasta de release antiga, que já não existe) |

Pontos de atenção:

- O healthcheck do `edge-caddy` só confere a API admin do Caddy (`127.0.0.1:2019/config/`), não
  se os sites respondem.
- `unless-stopped` só age se o processo **morrer**. Um processo travado continua "Up", e um container
  em loop de reinício não avisa ninguém. Olhe `restarts` e `oom`.
- O worker da conta roda `queue:work --max-time=3600`: ele para sozinho depois de 1 hora e o
  Docker sobe de novo. `restarts` do worker subindo devagar é esperado por isso.
- Limites de memória: conta app 512m, worker 256m, scheduler 256m, http sem limite; Meu Hinário
  ssr 512m, gotenberg 1g, lyrics-browser 1g, os outros sem limite.

### Site 4clip.io

```bash
curl -sI https://4clip.io | grep -Ei '^(HTTP|last-modified|content-length|cache-control)'
# na VPS:
ls -la /srv/sites/4clip/
cat /var/lib/4clip-site/revision                     # revisão de 4clip/site que está no ar
systemctl list-timers 4clip-site-sync.timer          # próxima e última execução
systemctl status 4clip-site-sync.service --no-pager  # resultado da última execução
journalctl -u 4clip-site-sync -n 20 --no-pager       # "Site publicado: <revisão>" a cada publicação
```

O site é estático e não tem processo próprio. Se o `edge-caddy` está de pé, a rota `4clip` está
instalada e os arquivos estão em `/srv/sites/4clip`, o site responde.

A fonte é o repositório privado `4clip/site` (clone em `/Users/jeidison/Projects/4clip-site`). O
timer `4clip-site-sync` roda a cada minuto `/usr/local/sbin/4clip-site-sync`, que busca a `main` em
`/srv/site-src` com a chave somente leitura `/root/.ssh/4clip-site-deploy` e publica com
`rsync --delete` quando a revisão muda ([DEPLOY.md, seção do site](DEPLOY.md#3-site-4clipio)).
Para saber se o que está no ar é a `main` atual:

```bash
git -C /Users/jeidison/Projects/4clip-site fetch -q && git -C /Users/jeidison/Projects/4clip-site rev-parse origin/main
ssh root@82.112.244.150 cat /var/lib/4clip-site/revision
```

Iguais: está em dia. Diferentes por mais de um minuto: veja o journal. Erros comuns:
`Permission denied (publickey)` (chave de deploy não cadastrada ou removida de `4clip/site`) e
"Sem index.html" (a `main` está sem a página inicial; nada foi publicado).

> Em 26/11/2026 o timer ainda **não estava ligado**: a organização está com deploy keys
> desativadas. Até o dono habilitar e a chave ser cadastrada, `/var/lib/4clip-site/revision` pode
> não existir e o site só muda pela publicação manual descrita no DEPLOY.md.

### Conta (conta.4clip.io)

```bash
curl -s -o /dev/null -w '%{http_code}\n' http://127.0.0.1:8091/up    # direto, sem passar pelo edge
curl -s -o /dev/null -w '%{http_code}\n' https://conta.4clip.io/up   # pelo edge
ls /var/www/4clip-conta/storage/framework/down 2>/dev/null && echo "EM MANUTENÇÃO"
cat /var/www/4clip-conta/storage/app/release-revision.txt            # revisão publicada
cd /var/www/4clip-conta/deploy/production && docker compose ps
```

Se `8091/up` dá 200 e o externo não, o problema está no edge ou no DNS, não no Laravel.

A revisão no ar deve bater com a `main` do `4clip/conta` no GitHub (o `publicar.sh` só publica a
`main` igual à `origin/main`).

Agendador, fila e chave das licenças:

```bash
cd /var/www/4clip-conta/deploy/production
docker compose logs --since 2h worker scheduler
docker compose exec -T -u www-data app php artisan schedule:list
docker compose exec -T -u www-data app php artisan queue:failed
docker compose exec -T -u www-data app php artisan license:check
```

- O agendador roda `model:prune` (DeviceAuthorization) às 04:10 e `sanctum:prune-expired` às 04:20.
  "No scheduled commands are ready to run" fora desses horários é normal.
- Nenhuma classe do app usa fila hoje, então `queue:failed` deve vir vazio. Esse comando ainda não
  foi rodado em produção: **precisa conferir** na primeira vez.
- `license:check` deve dizer que a chave `2026-11` foi carregada, com a pública esperada. A chave
  vem de `FOURCLIP_LICENSE_PRIVATE_KEY` no `.env` (gravado a partir da variável `ENV_FILE` a cada
  deploy); o arquivo `/etc/4clip-conta/license.pem` não existe mais, e isso é normal.

### Meu Hinário (divide a máquina)

```bash
curl -s -o /dev/null -w '%{http_code}\n' http://127.0.0.1:8080/
tail -3 /var/log/meuhinario-backup.log
tail -3 /var/log/meuhinario-scheduler.log
```

Os detalhes do Meu Hinário ficam no repositório dele. Aqui está só o necessário para não ser
surpreendido.

### Edge

```bash
edge-site list                                   # esperado: 4clip-conta, 4clip, meuhinario
ls -la /srv/edge/caddy/sites/
docker inspect -f '{{.State.Health.Status}}' edge-caddy
```

`/srv/edge` **não é um clone git**: é uma cópia de `/Users/jeidison/Projects/vps-hinario`. Para
saber se diverge, compare os arquivos com o repositório local (em 26/11/2026 estavam iguais).

### GitHub (app)

```bash
gh run list --repo 4clip/4clip -L 5
gh release list --repo 4clip/downloads -L 3
gh release view --repo 4clip/downloads --json tagName,assets --jq '.tagName, .assets[].name'
```

A última release de `4clip/downloads` deve ter os 3 pacotes, `4clip-update.json`,
`4clip-update.json.sig` e `SHA256SUMS.txt`. Sem o feed, os apps instalados não ficam sabendo da
versão nova (veja [DEPLOY.md, Feed de atualização](DEPLOY.md#feed-de-atualização)).

`4clip/4clip` é privado e o Actions dele consome minutos pagos. Com a cobrança da organização
bloqueada, os runs não começam (ou falham logo, com aviso de cobrança). Isso não derruba nada que
está no ar, mas impede qualquer versão nova do app.

## Logs

| O quê | Comando ou caminho |
|---|---|
| Acesso e TLS de todos os sites | `docker logs -f edge-caddy 2>&1` (JSON; parte sai no stderr, por isso o `2>&1`) |
| Conta (php-fpm, worker, scheduler, Caddy interno) | `cd /var/www/4clip-conta/deploy/production && docker compose logs --since 1h app worker scheduler http` |
| Laravel da conta | `/var/www/4clip-conta/storage/logs/laravel-AAAA-MM-DD.log` (diário, nível info) |
| Meu Hinário | `docker compose logs` em `/var/www/meuhinario/deploy/staging`, `/var/log/meuhinario-*.log` |
| Sistema | `journalctl -p warning --since today` |
| Atualizações automáticas | `tail /var/log/unattended-upgrades/unattended-upgrades.log` |

Em 26/11/2026 a pasta de logs do Laravel da conta estava vazia (só o `.gitignore`): foi recriada
às 10:53 UTC, no deploy da manhã, e ainda não tinha registro.

Os e-mails da conta (código do cadastro, redefinição de senha) saem por SMTP, como
`contato@4clip.io`. Falha de envio aparece nesse log; se `MAIL_MAILER` voltar a `log` na `ENV_FILE`,
os e-mails passam a ir só para o log e ninguém consegue se cadastrar.

Filtros úteis no log do edge:

```bash
# Status por host nas últimas 24 h
docker logs --since 24h edge-caddy 2>&1 \
  | grep -o '"host":"[^"]*".*"status":[0-9]*' \
  | sed -E 's/.*"host":"([^"]*)".*"status":([0-9]+)$/\1 \2/' \
  | sort | uniq -c | sort -rn

# Só respostas 5xx da última hora
docker logs --since 1h edge-caddy 2>&1 | grep -E '"status":5[0-9][0-9]'

# Avisos e erros do Caddy
docker logs --since 24h edge-caddy 2>&1 | grep -E '"level":"(error|warn)"'
```

O Caddy registra como `error` as linhas de acesso com resposta 5xx. Nem todo `error` é falha do
Caddy; olhe o `status` e o horário. Em 26/11/2026 havia 31 linhas `error` de `conta.4clip.io` nas
últimas 24 h, provavelmente das janelas de manutenção dos deploys (**não investigado a fundo**).

Tamanho dos logs do Docker (não há rotação, veja as lacunas):

```bash
for c in $(docker ps -q); do
  echo "$(docker inspect -f '{{.Name}}' $c) $(du -h $(docker inspect -f '{{.LogPath}}' $c) | cut -f1)"
done
```

Em 26/11/2026 o maior era o do `edge-caddy`, com 5,7 MB.

## Certificados

Todos são Let's Encrypt, emitidos e renovados sozinhos pelo `edge-caddy` (dados no volume
`edge_caddy-data`). Não existe alerta de vencimento.

| Domínio | Emissor | Vence em |
|---|---|---|
| 4clip.io | Let's Encrypt YE2 | 23/02/2027 |
| www.4clip.io | Let's Encrypt YE2 | 23/02/2027 |
| conta.4clip.io | Let's Encrypt YE1 | 23/02/2027 |
| meuhinario.com.br | Let's Encrypt YE2 | 09/01/2027 |

```bash
for d in 4clip.io www.4clip.io conta.4clip.io meuhinario.com.br; do
  printf "%s: " $d
  echo | openssl s_client -servername $d -connect $d:443 2>/dev/null | openssl x509 -noout -enddate
done
```

O Caddy renova bem antes do vencimento. Se faltarem menos de 30 dias e a data não mudou, algo está
errado: veja [Certificado vencendo ou inválido](#certificado-vencendo-ou-inválido).

`www.meuhinario.com.br` resolve para a VPS, mas não tem rota nem certificado no edge: dá erro de TLS.
Pode ser proposital; não é do 4clip.

## Backups

| O quê | Como é copiado | Onde fica | Limpeza |
|---|---|---|---|
| SQLite da conta | `backup-sqlite.py`, **só no deploy**, antes das migrations | `/var/www/4clip-conta/storage/app/backups/4clip-conta_*.sqlite` | Guarda 30 |
| SQLite + código da conta | `install-release.sh`, **só no deploy** | `/var/backups/4clip-conta/release-<UTC>-<rev>/` | Nenhuma |
| Cópia manual da troca de nome | feita uma vez em 26/11/2026 | `/root/backup-renomeia-20261126T105409Z` (banco, rotas do edge, `.env` e pasta da chave anterior) | — |
| SQLite do Meu Hinário | cron diário às 03:15 (`/etc/cron.d/meuhinario-staging`) | `/var/www/meuhinario/storage/app/backups/staging_*.sqlite` | Guarda 14 |
| Releases do Meu Hinário | deploy | `/var/backups/meuhinario/release-*` (a pasta toda tem 2,4 GB, quase tudo em `release-*`) | Nenhuma |
| Chave das licenças | Na variável `ENV_FILE` do `4clip/conta` (GitHub) e nas cópias do `.env` de cada deploy; **cópia offline não registrada** | `FOURCLIP_LICENSE_PRIVATE_KEY` no `.env`; `/var/backups/4clip-conta/release-*/env` | — |
| Site 4clip.io | O próprio repositório `4clip/site` (GitHub) | `/srv/sites/4clip` (cópia publicada), `/srv/site-src` (clone) | — |

Fora o que mora no GitHub (código, site, `ENV_FILE`), tudo fica no mesmo disco da VPS: banco e
backups não saem da máquina. Snapshots do painel da Hostinger não
foram conferidos: **precisa conferir** no hPanel.

Conferir:

```bash
ls -la /var/www/4clip-conta/storage/app/backups/
ls /var/backups/4clip-conta/release-*/ ; du -sh /var/backups/*
ls /var/www/meuhinario/storage/app/backups | tail -3
tail -3 /var/log/meuhinario-backup.log
```

Em 26/11/2026 a cópia mais nova do banco da conta era `4clip-conta_20261126_105620.sqlite`, do
deploy das 10:56 UTC. Tudo o que for gravado depois disso **não tem cópia** até o próximo deploy ou
até alguém fazer uma à mão:

```bash
cd /var/www/4clip-conta/deploy/production && python3 backup-sqlite.py
```

O script faz uma cópia consistente (API de backup do SQLite), roda `PRAGMA integrity_check` e
guarda as 30 últimas. Ele grava em `storage/app/backups`, então **muda o disco**, mas não mexe no
banco.

## Rotina sugerida

### Diária (2 minutos)

1. Rodar o bloco [De fora](#de-fora-do-seu-computador): 200, 301, 200 e 200.
2. Na VPS: `docker ps --format '{{.Names}}\t{{.Status}}'`. São 11 containers e o `edge-caddy`
   deve estar `healthy`.
3. `docker logs --since 24h edge-caddy 2>&1 | grep -cE '"status":5[0-9][0-9]'` perto de zero
   (fora de janelas de deploy).
4. `df -h /` abaixo de 80%.

Evite domingo e horários de culto para qualquer manutenção que derrube algo.

### Semanal (15 minutos)

1. Certificados (bloco acima): a data de vencimento muda quando chega perto do fim.
2. Logs do Laravel da conta: `ls /var/www/4clip-conta/storage/logs/` e `grep -c ERROR` no mais
   recente.
3. `queue:failed` e `license:check` (bloco da conta).
4. Contagem de registros, só leitura. O `sqlite3` de linha de comando **não está instalado** na VPS;
   use o `python3` em modo `ro`:
   ```bash
   python3 -c 'import sqlite3
   db = sqlite3.connect("file:/var/www/4clip-conta/database/database.sqlite?mode=ro", uri=True)
   for t in ("users", "subscriptions", "failed_jobs"):
       print(t, db.execute(f"select count(*) from {t}").fetchone()[0])'
   ```
   Se alguma tabela não existir com esse nome, o comando avisa; confira com
   `select name from sqlite_master where type='table'`.
5. Enquanto não houver backup automático: rodar o `backup-sqlite.py` (acima) e trazer a cópia para
   fora da VPS:
   ```bash
   scp root@82.112.244.150:'/var/www/4clip-conta/storage/app/backups/4clip-conta_*.sqlite' ~/Backups/4clip-conta/
   ```
6. `docker system df` e `du -sh /var/backups/*`: limpar se crescer demais.
7. Reboot pendente e atualizações: `ls /var/run/reboot-required` e
   `tail /var/log/unattended-upgrades/unattended-upgrades.log`.
8. Tentativas de login no SSH: `journalctl -u ssh --since -7d | grep -ciE 'failed password|invalid user'`.
9. GitHub: o bloco [GitHub (app)](#github-app).

## Roteiro de incidente

Regra geral: **primeiro descubra se é um serviço só ou o edge inteiro.** Se 4clip.io, conta e
Meu Hinário caíram juntos, o problema é o `edge-caddy`, o DNS ou a máquina.

Evite `docker restart edge-caddy`: derruba todos os sites por alguns segundos. Prefira
`edge-site reload`, que valida a configuração antes de recarregar.

| Sintoma | Vá para |
|---|---|
| Só 4clip.io fora | [Site fora](#site-fora-4clipio) |
| 4clip.io, conta e Meu Hinário fora juntos | [Edge fora](#edge-fora-todos-os-sites) |
| Conta com erro, 502 ou sem responder | [Conta fora](#conta-fora-conta4clipio) |
| Conta responde 503 | [503 de manutenção esquecido](#503-de-manutenção-esquecido) |
| Erro de certificado no navegador | [Certificado vencendo ou inválido](#certificado-vencendo-ou-inválido) |
| Container reiniciando sem parar ou `oom=true` | [Container em loop ou sem memória](#container-em-loop-ou-sem-memória) |
| `df -h /` perto de 100% | [Disco cheio](#disco-cheio) |
| Banco da conta corrompido ou com dados estragados | [Restaurar o backup do SQLite da conta](#restaurar-o-backup-do-sqlite-da-conta) |
| App não vê a versão nova | [GitHub (app)](#github-app) e [DEPLOY.md, Feed de atualização](DEPLOY.md#feed-de-atualização) |

### Site fora (4clip.io)

1. De fora: `curl -sI https://4clip.io`.
2. Os outros sites respondem? Se não, vá para [Edge fora](#edge-fora-todos-os-sites).
3. Na VPS, os arquivos estão lá?
   ```bash
   ls -la /srv/sites/4clip/index.html
   ```
   Se `index.html` sumiu (um `rsync --delete` rodado da pasta errada, por exemplo), publique de novo
   a partir de `4clip/site`. Com o timer ligado, apague a revisão para forçar uma publicação
   **(muda o estado)**: `rm /var/lib/4clip-site/revision && systemctl start 4clip-site-sync.service`.
   Sem o timer, use a publicação manual de [DEPLOY.md, seção do site](DEPLOY.md#3-site-4clipio).
   A fonte está segura no GitHub.
4. A rota está instalada? `edge-site list` deve mostrar `4clip`. Se não, reinstale a partir do seu
   computador **(muda o edge)**. O `edge-site` lê o arquivo do disco da VPS:
   ```bash
   cd /Users/jeidison/Projects/4clip-site     # as rotas moram em 4clip/site
   scp deploy/caddy/4clip.caddy root@82.112.244.150:/tmp/4clip.caddy
   ssh root@82.112.244.150 edge-site install 4clip /tmp/4clip.caddy
   ```
5. DNS: `dig +short 4clip.io` deve dar 82.112.244.150. O DNS fica no hPanel da Hostinger.

### Edge fora (todos os sites)

1. `docker ps -a --filter name=edge-caddy` e `docker logs --tail 100 edge-caddy`.
2. Se parado: `cd /srv/edge && docker compose up -d` **(muda o estado)**.
3. Se rodando mas sem responder: `edge-site reload` **(recarrega a configuração)**. Se ela estiver
   inválida, o reload falha e mostra o erro.
4. `ss -tlnp | grep -E ':(80|443) '` para ver se as portas estão abertas.
5. Máquina inacessível por SSH: console da VPS no hPanel da Hostinger.

### Conta fora (conta.4clip.io)

1. Na VPS: `curl -s -o /dev/null -w '%{http_code}\n' http://127.0.0.1:8091/up`.
   - 200 aqui e erro de fora: olhe `edge-site list` (deve ter `4clip-conta`) e o log do edge
     (`reverse_proxy` para `4clip-conta-http:80`).
   - 503 aqui: veja [503 de manutenção esquecido](#503-de-manutenção-esquecido).
   - Outro erro aqui também: siga.
2. `cd /var/www/4clip-conta/deploy/production && docker compose ps`.
3. `docker compose logs --tail 100 app http`.
4. `ls /var/www/4clip-conta/storage/logs/` e veja o arquivo do dia.
5. Container parado: `docker compose up -d app worker scheduler http` **(muda o estado)**.
6. Depois de um deploy com problema: o deploy que falha deixa o site em manutenção e mostra a pasta
   da cópia. O rollback está em [DEPLOY.md, Rollback](DEPLOY.md#rollback) e em `docs/DEPLOY.md` do
   `4clip/conta`.
7. Rota do edge sumiu (`edge-site list` sem `4clip-conta`) **(muda o edge)**:
   ```bash
   cd /var/www/4clip-conta && edge-site install 4clip-conta deploy/caddy/4clip-conta.caddy
   ```
8. Mexeu na configuração? Ela vem da variável `ENV_FILE`: edite a variável e rode o `publicar.sh`
   (mudança feita só no `.env` da VPS se perde no próximo deploy). Numa emergência, depois de
   editar o `.env` da VPS, a config está em cache (`bootstrap/cache/config.php`): sem o `optimize` e
   o restart, a mudança não vale **(muda o estado)**:
   ```bash
   cd /var/www/4clip-conta/deploy/production
   docker compose run --rm -T --no-deps -u www-data app php artisan optimize
   docker compose restart app worker scheduler
   ```

Impacto para as igrejas: o app desktop aguenta a conta fora. A licença guardada vale até 30 dias sem
internet, e o bloqueio só é decidido ao abrir o app; nada muda com o app aberto ou no ar. Mas
ninguém consegue entrar, assinar ou trocar de computador enquanto a conta estiver fora. A 0.2.0
não confere licença; a 0.2.1 é a primeira que confere.

### 503 de manutenção esquecido

Sintoma: `conta.4clip.io` responde 503, e `/up` também.

```bash
ls -la /var/www/4clip-conta/storage/framework/down     # existe = em manutenção
cat /var/www/4clip-conta/storage/app/release-revision.txt
ls -d /var/backups/4clip-conta/release-* | tail -1      # último deploy
```

1. Descubra por que ficou em manutenção. O `install-release.sh` só roda `artisan up` no fim; se
   parou no meio, o `trap ERR` deixou o site fechado de propósito. Veja a saída do deploy e o log
   do app antes de abrir.
2. Se o deploy terminou bem e só faltou abrir **(muda o estado)**:
   ```bash
   cd /var/www/4clip-conta/deploy/production && docker compose exec -T app php artisan up
   curl -s -o /dev/null -w '%{http_code}\n' http://127.0.0.1:8091/up
   ```
3. Se o deploy falhou no meio, não abra direto: faça o rollback ([DEPLOY.md, Rollback](DEPLOY.md#rollback))
   ou rode o deploy de novo. Se o `trap ERR` mostrou a pasta da cópia, é dela que o rollback parte.

Se `storage/framework/down` **não** existe e mesmo assim sai 503, o problema não é a manutenção:
olhe o log do edge (`docker logs --since 1h edge-caddy 2>&1 | grep conta.4clip.io`) e siga
[Conta fora](#conta-fora-conta4clipio).

### Certificado vencendo ou inválido

1. `docker logs --since 72h edge-caddy 2>&1 | grep -iE 'acme|certificate|tls' | tail -50`.
2. Causas comuns:
   - DNS não aponta para 82.112.244.150 (`dig +short <domínio>`). O DNS fica no hPanel da Hostinger.
   - Porta 80 ou 443 bloqueada (o firewall do painel da Hostinger não foi conferido).
   - Limite de emissões do Let's Encrypt depois de muitas tentativas: espere e não fique reiniciando.
3. Apagar o volume `edge_caddy-data` obriga a emitir tudo de novo. Não apague.
4. Depois de corrigir a causa: `edge-site reload` **(recarrega)**.

### Container em loop ou sem memória

```bash
docker inspect -f '{{.Name}} restarts={{.RestartCount}} oom={{.State.OOMKilled}} exit={{.State.ExitCode}}' $(docker ps -aq)
docker logs --tail 100 <container>
free -m
journalctl -k --since today | grep -i oom
```

1. `restarts` subindo rápido: o processo morre logo depois de subir. A causa costuma estar nas
   últimas linhas do `docker logs`. O worker da conta é exceção: ele sobe de novo a cada hora de
   propósito (`--max-time=3600`).
2. `oom=true`: o container passou do próprio limite de memória (veja os limites em
   [Containers e restart policy](#containers-e-restart-policy)) ou a máquina ficou sem memória.
   Não há swap, então não há margem.
3. Container da conta parado ou em loop: siga [Conta fora](#conta-fora-conta4clipio). Do Meu
   Hinário: o roteiro fica no repositório dele; aqui só confira se ele está afetando a máquina
   inteira (memória, disco).

### Disco cheio

```bash
df -h /
du -xh --max-depth=1 / 2>/dev/null | sort -h | tail
docker system df
du -sh /var/backups/* /var/www/*/storage/app/backups
journalctl --disk-usage
```

Onde costuma sobrar espaço (em 26/11/2026):

| O quê | Tamanho | Como liberar (**apaga dados**) |
|---|---|---|
| Imagens Docker sem uso | ~10 GB recuperáveis | `docker image prune -a` (confira antes com `docker image ls`) |
| Build cache | ~3,6 GB recuperáveis | `docker builder prune` |
| `/var/backups/meuhinario/release-*` | quase todos os 2,4 GB da pasta | Apagar as pastas mais antigas, mantendo as últimas |
| `/var/backups/4clip-conta/release-*` | 3,3 MB | Idem, quando crescer |
| Logs JSON do Docker | crescem sem limite | Configurar rotação (veja as lacunas) |
| Journal | ~190 MB | `journalctl --vacuum-size=200M` |

SQLite com disco cheio pode corromper o banco. Depois de liberar espaço, rode o `integrity_check` no
banco da conta (passo 2 da restauração abaixo, apontando para `database/database.sqlite`).

### Depois de qualquer incidente

1. Rode de novo o bloco [De fora](#de-fora-do-seu-computador) e confira os 11 containers.
2. Se a conta ficou fora ou o banco foi mexido, faça uma cópia na hora com o `backup-sqlite.py`
   (veja [Backups](#backups)).
3. Anote o que houve, o horário e o que foi feito. Hoje não há outro registro além dos logs, e o
   log do Docker não tem rotação nem histórico longo garantido.

## Restaurar o backup do SQLite da conta

Use quando o banco corrompeu ou um deploy estragou dados. **Isso substitui o banco em produção:
tudo o que foi gravado depois da cópia se perde.** Faça com calma e guarde o banco atual antes.

1. Escolha a cópia:
   ```bash
   ls -la /var/www/4clip-conta/storage/app/backups/    # 4clip-conta_AAAAMMDD_HHMMSS.sqlite
   ls /var/backups/4clip-conta/release-*/              # application.tar.gz e database.sqlite
   ```
   A pasta do primeiro deploy (`release-20261125T202030Z-*`) só tem `application.tar.gz`: ainda não
   existia banco para copiar.
2. Confira a integridade da cópia (só leitura):
   ```bash
   python3 -c 'import sqlite3, sys
   print(sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True).execute("PRAGMA integrity_check").fetchone()[0])' \
     /var/www/4clip-conta/storage/app/backups/4clip-conta_AAAAMMDD_HHMMSS.sqlite
   ```
   Deve responder `ok`.
3. Coloque em manutenção e pare quem escreve no banco:
   ```bash
   cd /var/www/4clip-conta/deploy/production
   docker compose exec -T app php artisan down
   docker compose stop worker scheduler
   ```
4. Guarde o banco atual, mesmo que esteja ruim:
   ```bash
   cd /var/www/4clip-conta/database
   G=/var/backups/4clip-conta/antes-restauracao-$(date -u +%Y%m%dT%H%M%SZ)
   mkdir -p "$G"
   cp -a database.sqlite* "$G"/
   ls -la "$G"
   ```
   O `database.sqlite*` leva junto `-wal` e `-shm`, se existirem.
5. Troque o arquivo e acerte o dono. O app roda como www-data (uid 33), e algumas cópias estão como
   root (a de 26/11 10:56, por exemplo):
   ```bash
   rm -f database.sqlite-wal database.sqlite-shm
   cp /var/www/4clip-conta/storage/app/backups/4clip-conta_AAAAMMDD_HHMMSS.sqlite database.sqlite
   chown 33:33 database.sqlite
   ```
   Se a cópia escolhida for de uma pasta `release-*`, troque o caminho do `cp` por
   `/var/backups/4clip-conta/release-<UTC>-<rev>/database.sqlite`.
6. Suba de novo:
   ```bash
   cd /var/www/4clip-conta/deploy/production
   docker compose start worker scheduler
   docker compose exec -T app php artisan up
   curl -s -o /dev/null -w '%{http_code}\n' http://127.0.0.1:8091/up
   ```
7. Se a cópia for de antes de uma migration nova, o código atual pode esperar tabelas que a cópia não
   tem. Nesse caso volte também o código da mesma pasta `release-*` (rollback em
   [DEPLOY.md, Rollback](DEPLOY.md#rollback)) ou rode o deploy da revisão atual, que aplica as
   migrations.

Sessões, cache e fila também moram no SQLite. Depois de restaurar, quem estava logado pode precisar
entrar de novo, e o app desktop pode precisar renovar a licença.

Os passos 3 a 6 seguem o que `deploy.sh` e `install-release.sh` fazem, mas **ainda não foram
ensaiados em produção**. Vale ensaiar numa cópia local antes de precisar.

## Lacunas atuais

O que **não existe** hoje, com sugestões baratas. Nada disso foi feito ainda.

### Sem alertas

- Nenhum monitor externo de disponibilidade (4clip.io, conta.4clip.io/up, meuhinario.com.br).
- Nenhum alerta de vencimento de certificado.
- Nenhum alerta de disco ou memória. O `sysstat` coleta, mas ninguém lê.
- Nenhum rastreamento de erros (Sentry ou parecido). Os erros da conta só vão para
  `storage/logs/laravel-*.log`.
- O SMTP da conta existe (`contato@4clip.io`), mas nada manda alerta por e-mail.
- Sem monitoramento de `failed_jobs` nem de falha do agendador.
- Nenhum agente de monitoramento na VPS. O pacote de observabilidade de outro projeto
  (`/Users/jeidison/Projects/observability`, SigNoz + Metabase + OpenReplay) pede ~10 GB de memória:
  pesado demais para dividir esta máquina.

Sugestões:

1. **Uptime externo gratuito** (UptimeRobot, Better Stack ou parecido, no plano grátis): três
   monitores HTTP de 5 em 5 minutos em `https://4clip.io/`, `https://conta.4clip.io/up` e
   `https://meuhinario.com.br/`, com alerta por e-mail ou Telegram. A maioria desses serviços também
   avisa vencimento de certificado. É a medida de maior efeito pelo menor custo.
2. **Healthchecks.io** (ou parecido, plano grátis) para as tarefas agendadas: acrescentar um `curl`
   no fim do backup (hoje não existe); se o ping não chegar no horário, vem o alerta.
3. **Cron simples na VPS** que confere `df` e `free` e chama um webhook de chat quando passar de um
   limite (ou um e-mail, agora que há SMTP).

### Backups

- **Sem backup periódico do SQLite da conta.** Só há cópia no deploy.
- **Nenhum backup sai da VPS.** Se o disco ou a máquina se perder, vai tudo junto.
- **A chave de licenças não tem cópia offline registrada.** Ela saiu do `.pem` da VPS e hoje vive
  na variável `ENV_FILE` do `4clip/conta` (e nas cópias do `.env` em
  `/var/backups/4clip-conta/release-*/`). Sem a chave, o servidor não emite licenças que os apps
  publicados aceitem, e trocar a chave exige um build novo do app. Como a `ENV_FILE` é variável e
  não secret, quem lê o `4clip/conta` também a vê.
- `/root/backup-renomeia-20261126T105409Z` ainda guarda a pasta da chave antiga e um `.env`: trate
  como segredo ou apague quando não precisar mais.
- `/var/backups/4clip-conta` e `/var/backups/meuhinario` crescem sem limpeza.

Sugestões:

1. Cron diário, como já se faz no Meu Hinário. Exemplo de `/etc/cron.d/4clip-conta` (horário fora
   das limpezas das 04:10 e 04:20):
   ```
   45 3 * * * root /usr/bin/python3 /var/www/4clip-conta/deploy/production/backup-sqlite.py >> /var/log/4clip-conta-backup.log 2>&1
   ```
   Com uma entrada em `/etc/logrotate.d/` para esse log. O melhor lugar para versionar isso é o
   `deploy/production` do `4clip/conta`, instalado pelo `install-release.sh`.
2. Cópia para fora da máquina: `rsync` diário das pastas de backup para outro lugar, ou um bucket
   barato (Backblaze B2, por exemplo) com `restic` ou `rclone`, criptografado.
3. Guardar uma cópia da chave de licenças (a linha `FOURCLIP_LICENSE_PRIVATE_KEY`) num cofre de
   senhas ou mídia offline.
4. Conferir no hPanel se há snapshot automático da VPS.
5. Limpeza: manter só as últimas N pastas `release-*`.

### Segurança da máquina

- **UFW inativo** e sem fail2ban. O firewall do painel da Hostinger não foi conferido.
- **SSH na porta 22 com `PermitRootLogin yes` e `PasswordAuthentication yes`**: senha liberada para
  root.
- **Reboot pendente.** O `unattended-upgrades` instala as atualizações de segurança, mas sem
  `Automatic-Reboot` nem aviso por e-mail.
- Imagens Docker não se atualizam sozinhas (`caddy:2.11-alpine` no edge, `caddy:2` sem versão fixa
  no `http` da conta, gotenberg, meilisearch).

Sugestões:

1. Desligar senha no SSH (`PasswordAuthentication no`, e `PermitRootLogin prohibit-password`),
   mantendo a chave. **Confirme antes que a chave funciona numa segunda sessão aberta**, para não se
   trancar fora.
2. Instalar `fail2ban` com a jail padrão do SSH.
3. Ligar o firewall do painel da Hostinger liberando só 22, 80 e 443 (e 443/UDP), ou o UFW com o
   mesmo. O Docker publica portas por cima do UFW; aqui isso não é problema, porque 80 e 443 devem
   ficar abertas e as portas internas já estão só em `127.0.0.1`.
4. Marcar uma janela de reboot (madrugada de dia útil, longe de culto) e reiniciar quando
   `/var/run/reboot-required` existir. Todos os containers têm `unless-stopped` e voltam sozinhos;
   confira com o bloco [De fora](#de-fora-do-seu-computador) depois.

### Robustez

- Sem healthcheck do Docker na conta e no Meu Hinário: um processo travado continua "Up".
- O healthcheck do `edge-caddy` só testa a API admin.
- Logs JSON do Docker sem `max-size`/`max-file` (não existe `/etc/docker/daemon.json`).
- `/var/log/meuhinario-*.log` sem entrada no logrotate.
- Sem swap: um pico de memória (gotenberg e lyrics-browser têm limite de 1g cada) pode acionar o
  OOM killer sem aviso.
- Cerca de 14 GB recuperáveis em imagens e build cache do Docker; nada limpa sozinho.
- O container `meuhinario-staging-gotenberg-1` ainda tem o rótulo de compose de uma pasta de release
  antiga (`/var/www/meuhinario-releases/20261013-v2/deploy/staging`), que não existe mais no disco
  (em `/var/www/meuhinario-releases` só há `previous-20261013`).
- Detalhes do `4clip.caddy`, sem impacto na disponibilidade: o 404 e o redirect de `www.4clip.io`
  saem sem HSTS e com `server: Caddy`, e `/docs` (sem `.html`) sai sem `Cache-Control`.

Sugestões:

1. Healthcheck no compose da conta, por exemplo no serviço `http` chamando `/up`. Healthcheck sozinho
   não reinicia o container; ele só marca `unhealthy`, o que um cron ou o `docker ps` mostra.
2. `/etc/docker/daemon.json` com `"log-driver": "json-file"` e
   `"log-opts": {"max-size": "10m", "max-file": "3"}`. Vale só para containers recriados depois e
   exige reiniciar o Docker, o que derruba tudo por alguns instantes: faça na janela de reboot.
3. Entrada em `/etc/logrotate.d/` para `/var/log/meuhinario-*.log`.
4. Um swapfile pequeno (2 a 4 GB) como margem para picos.
5. `docker image prune` e `docker builder prune` de vez em quando, conferindo antes o que vai sair.

### Repositórios privados e cobrança do GitHub

- `4clip/4clip`, `4clip/conta` e `4clip/site` são privados; só `4clip/downloads` e `4clip/.github`
  são públicos.
- O Actions de repositório privado consome minutos pagos, e a cobrança da conta GitHub está
  bloqueada. Hoje nenhum workflow do `4clip/4clip` nem do `4clip/conta` roda: nenhum build ou release
  do app sai até o dono resolver Settings › Billing da organização. O deploy da conta segue pelo
  `publicar.sh` e o do site pelo timer da VPS, os dois fora do Actions.
- A organização está com deploy keys desativadas, o que deixa o timer do site desligado (veja
  [Site 4clip.io](#site-4clipio)).
- Com o código do app privado, vale a obrigação da GPL (libobs): entregar o código a quem recebe o
  app e pede. Ainda não há canal nem processo definido para esses pedidos (o natural é o `contato@4clip.io`).

### Produto e cobrança

Resolvido em 26/11/2026: SMTP (`contato@4clip.io`), Asaas de produção e Turnstile estão na
`ENV_FILE` da conta. A partir daqui, 401 no webhook do Asaas, falha de envio de e-mail ou erro do
Turnstile no login são incidentes, não o estado esperado.

O que ainda falta conferir:

- A **0.2.1** é a primeira versão compilada com `FOURCLIP_LICENSE_PUBLIC_KEYS` e a URL da conta; o
  binário e o fluxo completo (login por código, licença, renovação) ainda não foram registrados como
  conferidos. A 0.2.0 não confere licença.
- Se a chave pública do secret `FOURCLIP_LICENSE_PUBLIC_KEYS` bate com a de `config/fourclip.php`
  da conta (que o `license:check` do deploy confere contra a privada).
- Se o Turnstile cair, a conta recusa login, cadastro e "esqueci a senha" (falha fechada). Para
  desligá-lo às pressas, veja o `docs/DEPLOY.md` do `4clip/conta`.
