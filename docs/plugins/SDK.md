# SDK de plugins do 4clip

Um plugin instalável é um **programa pequeno feito com Qt** que roda em processo separado do
4clip. Se ele cair, nada sai do ar: o 4clip reinicia o processo (até 3 vezes por minuto) e o
input fica no último quadro. Desenho completo em [SISTEMA-DE-PLUGINS.md](SISTEMA-DE-PLUGINS.md).

## O mínimo

```cpp
#include "RunPlugin.h"
#include "FourclipPlugin.h"

class MeuPlugin : public fourclip::plugin::FourclipPlugin { /* manifest, activate, deactivate, runAction */ };

int main(int argc, char **argv)
{
    MeuPlugin plugin;
    return fourclip::plugin::sdk::runPlugin(argc, argv, plugin);
}
```

O alvo CMake liga só em `fourclip_plugin_sdk` (que traz `fourclip_plugin_api`) e no Qt. `runPlugin` lê
o convite do 4clip na entrada padrão, conecta, apresenta a versão do contrato e chama
`activate(host)`. O `host` é um `RemotePluginHost`: as mesmas funções do `PluginHost` dos
plugins internos, levadas ao 4clip por Qt Remote Objects.

Exemplo completo: [plugins/exemplo-externo](../../plugins/exemplo-externo) (`io.fourclip.exemplo`):
registra o tipo de input `contador`, a ação `io.fourclip.exemplo.contar` (desenha um quadro PNG
na pasta de dados, atualiza o cartão e publica o evento `exemplo.contou`; é também a "próxima"
do tipo, então a seta → e o `NextItem` da API contam) e a ação `io.fourclip.exemplo.cair` (encerra
o processo para mostrar o reinício). Mostra ainda a página do servidor local no input
(`CounterPage`), o controlador `CounterController` e o QML do pacote (`qml/`: página de
configuração com "Zerar" e a aba do input).

## `plugin.json`

Veja o do exemplo. Campos: `id` (domínio reverso, estável), `name`, `version` (`x.y.z`),
`vendor`, `description`, `apiMin`/`apiMax` (faixa de `ApiVersion`), `permissions`, `events`,
`actions`, `inputTypes` e `platforms` (`"macos-arm64": "bin/macos-arm64/<executável>"`).
O 4clip só aceita ações, tipos de input e eventos **declarados** aqui.

Permissões: `secrets` (cofre do sistema, com prefixo do plugin), `storage` (pasta de dados),
`localServer` (servidor em 127.0.0.1) e `network:<host>`. Elas aparecem ao operador na
instalação e são conferidas na revisão da loja. O 4clip confere no canal o que passa por ele
(segredos, quadros, ações, eventos); o que o processo faz por conta própria fica declarado.

## Quadros

O input de plugin mostra um arquivo de imagem 16:9: grave-o em `host.storagePath()` e chame
`setInputFrame(input, arquivo)`. Arquivo fora dessa pasta é recusado.

## Página web (servidor local)

Com a permissão `localServer` no `plugin.json`, o 4clip reserva uma porta livre em `127.0.0.1`
antes de iniciar o processo e a passa na variável de ambiente `FOURCLIP_PLUGIN_PORT`; leia com
`fourclip::plugin::sdk::localServerPort()` (`PluginEnvironment.h`) e abra o servidor **nessa porta**
e em `QHostAddress::LocalHost`. Se `host.showsWebPages()` (o motor tem a fonte de navegador),
chame `setInputWebPage(input, {url, tamanho, transparente})`: a página fica por cima do quadro.

O 4clip só aceita `http://127.0.0.1:<a porta reservada>/…`: nada de outra porta (a API do 4clip,
o servidor de outro plugin, um serviço qualquer deste computador), de `localhost`, de `https`
nem da internet. `url` vazia volta ao quadro. Use um caminho com segredo por execução (o exemplo
usa `/<aleatório>/`) e mande também o quadro: é o que fica se o plugin for desligado ou cair. A
página é carregada de novo a cada `setInputWebPage`: mande uma vez por input e atualize o
conteúdo pela própria página (o exemplo busca `count` a cada meio segundo). A porta muda a cada
início do processo (inclusive depois de uma queda).

## Telas: QML do pacote e controlador

As telas do plugin vêm na pasta `qml/` do pacote e rodam **no processo do 4clip**; a lógica fica
no processo do plugin, num `QObject` que o QML recebe como `controller`:

```cpp
host.registerController(&m_counter);                                     // antes das telas
host.registerSettingsPage(QUrl(QStringLiteral("qml/Configuracoes.qml"))); // Configurações › Plugins
host.registerWindow(QUrl(QStringLiteral("qml/Janela.qml")));              // raiz Window
type.formQml = QUrl(QStringLiteral("qml/Formulario.qml"));                // "Adicionar input"
type.tabQml = QUrl(QStringLiteral("qml/Aba.qml"));                        // painel de propriedades
```

- Caminhos **relativos à pasta do pacote**, sempre dentro de `qml/`. O 4clip recusa o que sair
  dela (`..`, caminho absoluto, `qrc:`, `http:`) e troca pelo arquivo instalado.
- O controlador atravessa como **réplica dinâmica** do Qt Remote Objects, por uma segunda conexão
  do mesmo canal: propriedades com `NOTIFY`, sinais e métodos (`Q_INVOKABLE`, slots) funcionam no
  QML como num objeto local, mas tudo é assíncrono (o valor de retorno de um método não chega ao
  QML). Use tipos simples (números, texto, `QVariantList`, `QVariantMap`); modelos de lista
  (`QAbstractItemModel`) ainda não atravessam. Um controlador por plugin. Ele chega ao 4clip um
  pouco depois das telas: até lá `controller` é `null`, e o 4clip recarrega as telas quando ele
  chega (e de novo depois de cada reinício).
- Importações permitidas: `QtQuick`, `QtQuick.Controls`, `QtQuick.Layouts`, `FourclipUi` (Theme,
  TButton, SettingsCard…) e caminhos relativos dentro de `qml/` (inclusive `.js` com `.import`).
  Arquivos da mesma pasta se enxergam sem importação. Nenhum `qmldir`. Com uma importação fora
  da lista em **qualquer** arquivo de `qml/`, o 4clip não carrega nenhuma tela do pacote (o motivo
  vai para o registro do plugin).
- Siga as regras do 4clip: cores e fontes pelo `Theme`, `TButton`, textos em `qsTr()`. As
  traduções do QML do pacote ainda não são carregadas.
- O QML do pacote não deve usar o singleton `App` do 4clip: fale só com o `controller`. Hoje o
  4clip não consegue impedir isso (ver "Segurança do QML do pacote" em
  [SISTEMA-DE-PLUGINS.md](SISTEMA-DE-PLUGINS.md)); a revisão da loja recusa.

Página de configuração, aba e janela recebem as mesmas propriedades que as dos plugins internos:
`controller` (todas), `form` e `inputId` (formulário e aba), `hostWindow` (janela).

## Empacotar e testar

```bash
fourclip-plugin-pack --genkey dev            # dev.key (privada) e dev.pub
fourclip-plugin-pack pasta-do-plugin meu.fourclipplugin
fourclip-plugin-pack pasta-do-plugin meu.fourclipplugin --sign dev.key --key-id dev
```

Pacote sem assinatura da loja só instala com Configurações › Plugins › Desenvolvedor ›
"Permitir plugins sem assinatura". Para testar a assinatura, coloque a chave pública em
`plugins/trustedKeys` (`"<keyId>:<base64>"`) e reabra o 4clip.

## Versões do canal

O canal é o `PluginBridge.rep` (Qt Remote Objects). Mudar esse arquivo muda a assinatura do
canal, e um plugin feito com o SDK antigo não conecta mais ("O 4clip não aceitou o plugin."):
recompile o plugin com o SDK da mesma versão do 4clip. Em 21/11/2026 o canal ganhou página web,
QML do pacote e controlador, e o `ApiVersion` foi para 2: o `plugin.json` precisa de `"apiMin": 2`
e `"apiMax": 2`. Um pacote com `apiMax` 1 é recusado na instalação, e um já instalado aparece
como "Feito para outra versão do 4clip" em vez de cair e reiniciar sem dizer o motivo.

Ainda não atravessam processos: consultas (`FourclipPlugin::query`), ações com parâmetros e
`Action::remote` (as ações dos instalados ficam fora da API de outro aparelho), `publishState` e
modelos de lista no controlador, e a prévia do rascunho no "Adicionar input"
(`InputType::draftPreview`, `InputType::draftControlsQml`, `FourclipPlugin::showDraft`/`clearDraft`,
`PluginHost::setDraftFrame`):
num tipo de plugin instalado, o diálogo mostra o aviso "Este plugin não mostra prévia aqui".
Também fica de fora `InputType::rundownCuesQuery` (itens da Programação com pedido ao plugin):
um tipo instalado não oferece nada no "+ Adicionar" além do próprio input.
