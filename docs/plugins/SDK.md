# SDK de plugins do Take

Um plugin instalável é um **programa pequeno feito com Qt** que roda em processo separado do
Take. Se ele cair, nada sai do ar: o Take reinicia o processo (até 3 vezes por minuto) e o
input fica no último quadro. Desenho completo em [SISTEMA-DE-PLUGINS.md](SISTEMA-DE-PLUGINS.md).

## O mínimo

```cpp
#include "RunPlugin.h"
#include "TakePlugin.h"

class MeuPlugin : public take::plugin::TakePlugin { /* manifest, activate, deactivate, runAction */ };

int main(int argc, char **argv)
{
    MeuPlugin plugin;
    return take::plugin::sdk::runPlugin(argc, argv, plugin);
}
```

O alvo CMake liga só em `take_plugin_sdk` (que traz `take_plugin_api`) e no Qt. `runPlugin` lê
o convite do Take na entrada padrão, conecta, apresenta a versão do contrato e chama
`activate(host)`. O `host` é um `RemotePluginHost`: as mesmas funções do `PluginHost` dos
plugins internos, levadas ao Take por Qt Remote Objects.

Exemplo completo: [plugins/exemplo-externo](../../plugins/exemplo-externo) (`app.take.exemplo`):
registra o tipo de input `contador`, a ação `app.take.exemplo.contar` (desenha um quadro PNG
na pasta de dados, atualiza o cartão e publica o evento `exemplo.contou`) e a ação
`app.take.exemplo.cair` (encerra o processo para mostrar o reinício).

## `plugin.json`

Veja o do exemplo. Campos: `id` (domínio reverso, estável), `name`, `version` (`x.y.z`),
`vendor`, `description`, `apiMin`/`apiMax` (faixa de `ApiVersion`), `permissions`, `events`,
`actions`, `inputTypes` e `platforms` (`"macos-arm64": "bin/macos-arm64/<executável>"`).
O Take só aceita ações, tipos de input e eventos **declarados** aqui.

Permissões: `secrets` (cofre do sistema, com prefixo do plugin), `storage` (pasta de dados),
`localServer` (servidor em 127.0.0.1) e `network:<host>`. Elas aparecem ao operador na
instalação e são conferidas na revisão da loja. O Take confere no canal o que passa por ele
(segredos, quadros, ações, eventos); o que o processo faz por conta própria fica declarado.

## Quadros

O input de plugin mostra um arquivo de imagem 16:9: grave-o em `host.storagePath()` e chame
`setInputFrame(input, arquivo)`. Arquivo fora dessa pasta é recusado.

## Empacotar e testar

```bash
take-plugin-pack --genkey dev            # dev.key (privada) e dev.pub
take-plugin-pack pasta-do-plugin meu.takeplugin
take-plugin-pack pasta-do-plugin meu.takeplugin --sign dev.key --key-id dev
```

Pacote sem assinatura da loja só instala com Configurações › Plugins › Desenvolvedor ›
"Permitir plugins sem assinatura". Para testar a assinatura, coloque a chave pública em
`plugins/trustedKeys` (`"<keyId>:<base64>"`) e reabra o Take.

Ainda não atravessam processos: `registerSettingsPage`, `registerWindow` e `registerController`
(QML do pacote fica para a próxima etapa), e a prévia do rascunho no "Adicionar input"
(`InputType::draftPreview`, `TakePlugin::showDraft`/`clearDraft`, `PluginHost::setDraftFrame`):
num tipo de plugin instalado, o diálogo mostra o aviso "Este plugin não mostra prévia aqui".
