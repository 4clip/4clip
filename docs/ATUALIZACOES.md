# Atualizações do 4clip

O 4clip descobre sozinho quando sai uma versão nova, avisa sem atrapalhar e se troca com
segurança no macOS, no Windows e no Linux. Telas em
[design/mockup/Updates.dc.html](../design/mockup/Updates.dc.html).

**Regra de ouro: nunca atrapalhar um evento ao vivo.** Procurar é leve (dois arquivos de poucos
KB) e pode acontecer a qualquer hora. Baixar o pacote é sempre um pedido do operador e nunca com
algo no ar: um download em andamento para quando uma transmissão, gravação, telão, saída externa
ou o MultiCorder liga. A troca só acontece com o 4clip fechado, quando o operador pede ("Reiniciar e
instalar") ou ao fechar o app com a versão já baixada.

## Como funciona

1. **Feed assinado.** Cada release publica, junto dos três pacotes, o `4clip-update.json` e o
   `4clip-update.json.sig`. O 4clip lê os dois de
   `https://github.com/4clip/downloads/releases/latest/download/` (o mesmo link fixo
   do site).
2. **Assinatura.** O `.sig` é uma assinatura Ed25519 sobre os bytes exatos do feed. O 4clip só
   confia nas chaves públicas embutidas em `src/update/UpdateKeys.cpp`. Feed sem assinatura, de
   outra chave ou alterado é ignorado.
3. **Pacote conferido.** O feed traz tamanho e SHA-256 de cada pacote. O download não aceita um
   byte além do tamanho, e o arquivo só fica se o SHA-256 bater; senão é apagado.
4. **Troca fora do app.** Ao sair, o 4clip deixa rodando um auxiliar (`resources/update/`) que
   espera o processo terminar, troca o app e, se pedido, abre o 4clip novo. Se algo falhar no meio,
   o 4clip antigo fica (ou volta) no lugar. O log fica em `<dados do 4clip>/updates/install.log`.

Formato do feed (`UpdateFeed`):

```json
{
  "format": 1,
  "channel": "stable",
  "version": "0.1.3",
  "publishedAt": "2026-12-02T12:00:00Z",
  "notes": "Uma novidade por linha",
  "packages": {
    "macos-arm64":  { "name": "4clip-macOS-arm64.dmg", "url": "https://…/v0.1.3/4clip-macOS-arm64.dmg", "size": 212000000, "sha256": "<hex>" },
    "windows-x64":  { "name": "4clip-Windows-x64.zip", "url": "…", "size": 0, "sha256": "…" },
    "linux-x86_64": { "name": "4clip-Linux-x86_64.AppImage", "url": "…", "size": 0, "sha256": "…" }
  }
}
```

Assinatura (`4clip-update.json.sig`, o mesmo formato do `SIGNATURE` dos plugins):

```json
{ "algorithm": "ed25519", "keyId": "<16 hex>", "signature": "<base64 de 64 bytes>" }
```

O `keyId` são os 8 primeiros bytes do SHA-256 da chave pública crua, em hex. O app e a pipeline
calculam do mesmo jeito, então id e chave nunca ficam desencontrados.

## Por sistema

| Sistema | Pacote | O auxiliar faz | Quando não dá |
|---|---|---|---|
| macOS | `4clip-macOS-arm64.dmg` | monta o DMG, confere a assinatura do `4clip.app` (`codesign --verify`), copia com `ditto`, troca o `.app` | rodando do DMG, de Downloads isolado pelo macOS (AppTranslocation) ou de pasta sem permissão |
| Windows | `4clip-Windows-x64.zip` | extrai ao lado da pasta do 4clip (`ZipFile` do .NET; o `Expand-Archive` quebra com o PowerShell 7 instalado) e troca as pastas por rename, com novas tentativas enquanto auxiliares do navegador saem | pasta sem permissão de gravação |
| Linux | `4clip-Linux-x86_64.AppImage` | copia ao lado e troca o arquivo por rename (`$APPIMAGE`) | fora do AppImage ou pasta sem permissão |

Nos casos em que não dá, o 4clip ainda avisa da versão nova, mas explica o motivo e aponta o site
em vez de baixar.

Sem notarização e sem certificado pago: um arquivo baixado pelo próprio 4clip (`QNetworkAccessManager`)
não ganha a quarentena do macOS nem a "Mark of the Web" do Windows, então o 4clip novo abre sem o
aviso do Gatekeeper nem do SmartScreen. A confiança vem da assinatura Ed25519 do feed e do SHA-256.

## Política

- **Procura automática:** ligada por padrão ("Procurar atualizações sozinho", em Configurações ›
  Sobre e em Configurações › Geral). A primeira é 2 minutos depois de abrir. Depois, uma vez por
  dia; o relógio confere de hora em hora.
- **Sem internet:** a procura automática falha em silêncio e tenta de novo na hora seguinte. A
  procura manual mostra o motivo.
- **Pular esta versão:** some o aviso dessa versão nas procuras automáticas. A procura manual
  ainda mostra a versão, e a seguinte avisa de novo.
- **Canal:** só estável por enquanto. O feed tem `channel` para um beta no futuro.
- **Privacidade:** a procura só lê dois arquivos públicos. O pedido leva o User-Agent
  `4clip/<versão> (<sistema>)`, sem id do computador, do projeto ou da igreja. O GitHub vê o IP,
  como em qualquer download do site.

## Chave de assinatura (quem administra)

A chave privada é gerada e guardada por quem administra o 4clip, nunca pelo repositório nem pelo
código. Com o OpenSSL 3 (no Mac: `brew install openssl@3`, o `openssl` do sistema é o LibreSSL e
não serve):

```bash
OPENSSL=/opt/homebrew/opt/openssl@3/bin/openssl   # Linux: openssl
$OPENSSL genpkey -algorithm ed25519 -out 4clip-update-key.pem
$OPENSSL pkey -in 4clip-update-key.pem -pubout -outform DER | tail -c 32 | base64
```

1. A última linha imprime a **chave pública** (44 caracteres terminando em `=`). Ela entra entre
   aspas na lista de `src/update/UpdateKeys.cpp`, num commit normal. Pode ser pública.
2. A **privada** vira o secret do Actions:
   `gh secret set FOURCLIP_UPDATE_SIGNING_KEY --repo 4clip/4clip < 4clip-update-key.pem`
3. Guarde o `.pem` num lugar seguro e fora do computador (gerenciador de senhas) e apague a cópia
   solta. Sem ele, nenhuma versão nova chega pelo atualizador às instalações que já existem: cada
   uma teria de baixar pelo site uma versão com chave nova.

A primeira versão com a chave embutida precisa ser instalada pelo site. Dali em diante, o
atualizador cuida das próximas.

**Troca de chave:** gere a nova e acrescente a pública dela em `UpdateKeys.cpp` **ao lado** da
antiga. Publique pelo menos uma versão assim, ainda assinada com a antiga. Só depois troque o
secret e, numa versão seguinte, tire a antiga da lista.

## Na release

O `.github/workflows/release.yml`, depois da release privada:

1. `tools/make-update-feed.py` monta o `4clip-update.json`: versão da tag, notas da release (em
   texto simples), e tamanho, SHA-256 e endereço de cada pacote na release do repositório público.
2. `tools/sign-update-feed.sh` confere que a chave do secret está em `UpdateKeys.cpp` (se não
   estiver, a release falha: os 4clip instalados recusariam o feed), assina e confere a
   assinatura.
3. Os dois arquivos sobem na release privada e vão junto na pública.

Sem o secret `FOURCLIP_UPDATE_SIGNING_KEY`, o passo avisa e é pulado. A release sai sem feed e os 4clip
instalados continuam vendo a versão anterior como a mais nova. Na cópia manual para o repositório
público (docs/BUILD.md), leve também os dois arquivos do feed.

## Código

- `src/update/`: `UpdateFeed` (leitura e limites), `UpdateFeedSignature` (Ed25519, reaproveita a
  verificação dos pacotes de plugin), `UpdateConfig` e `UpdateKeys.cpp` (endereço, chaves,
  sistema), `UpdateCheck` (feed e `.sig`), `UpdateDownload` (arquivo `.part`, tamanho e SHA-256),
  a porta `UpdateNetwork` (`QtUpdateNetwork` no app) e a porta `UpdateInstaller`
  (`ScriptUpdateInstaller` e o plano de cada sistema em `SystemUpdateInstaller.cpp`).
- `src/controllers/UpdateController` (`App.updates`): estados, procura diária, pular versão e a
  regra do ao vivo (`setOnAir`, ligado ao `OnAirWatch`). Instala em `applyOnQuit`, ligado ao
  `aboutToQuit`.
- QML: `UpdateChip` e `UpdateHost` (barra superior: aviso, diálogo e o "Reiniciar e instalar"), `UpdateDialog`/`UpdateDialogActions`, `SettingsAboutPage`
  (Configurações › Sobre) e `UpdateTexts` (os textos, no idioma atual).

## Testes

- `tst_updatefeed`: formato, limites e assinatura.
- `tst_updatecontroller`: regras com feed, rede e instalador falsos (ao vivo, pular, procura
  diária, pacote corrompido, instalar ao fechar).
- `tst_updateendtoend`: ponta a ponta com um feed servido por HTTP em 127.0.0.1, assinado com uma
  chave de teste gerada no próprio teste, a rede de verdade e, no macOS e no Linux, o auxiliar do
  AppImage trocando um arquivo de verdade.
- `tst_updatescripts`: os auxiliares de verdade num 4clip de mentira (macOS com DMG assinado
  ad-hoc; Windows com zip). Se o pacote não serve, o antigo fica.
- `tst_updatepipeline`: o feed montado e assinado pelos scripts da release (chave de teste) é
  aceito pelo app; com uma chave fora da lista embutida, o script se recusa.

O endereço do feed e as chaves ficam fixos no app (sem variável de ambiente que os troque): um
feed falso só entra num teste, montado como no `tst_updateendtoend`.
