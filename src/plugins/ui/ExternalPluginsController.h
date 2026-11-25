#pragma once

#include "ExternalPlugin.h"
#include "ExternalPluginModel.h"
#include "InputId.h"
#include "PackageInstaller.h"
#include "PackagePreview.h"
#include "PluginInstallation.h"

#include <QHash>
#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QSettings;

namespace fourclip {

class ExternalPluginSet;
class InputModel;
class PluginRegistry;

// Plugins instalados (Configurações › Plugins), exposto ao QML como App.externalPlugins.
// Carrega os instalados no registro antes do activateSaved(), instala de arquivo (com prévia),
// desinstala, troca de versão sem nunca mexer num plugin com input no ar ("Atualização pronta",
// aplicada quando ele sai do ar) e guarda a opção de desenvolvedor: sem ela, pacote sem
// assinatura da loja nunca instala nem roda.
class ExternalPluginsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{id, name, version, vendor, description, permissions: [{permission, text}], signed, keyId,
    //   problem, active, state, restarts, failureReason, versions, previousVersion, pendingVersion}]
    // state: "stopped" | "starting" | "running" | "restarting" | "failed"
    Q_PROPERTY(QVariantList plugins READ plugins NOTIFY changed)
    // Os mesmos, como modelo para os cartões (só os papéis que mudam são avisados).
    Q_PROPERTY(fourclip::ExternalPluginModel *model READ model CONSTANT)
    // "Permitir plugins sem assinatura" (opção de desenvolvedor).
    Q_PROPERTY(bool allowUnsigned READ allowUnsigned WRITE setAllowUnsigned NOTIFY allowUnsignedChanged)

public:
    struct Dependencies
    {
        QSettings *settings = nullptr;
        PluginRegistry *registry = nullptr;
        InputModel *inputs = nullptr;
        std::function<QList<InputId>()> onAir; // program e overlays (o preview não conta)
        QString root;                          // pasta dos pacotes instalados
        ExternalPluginOptions options;
    };

    explicit ExternalPluginsController(Dependencies dependencies, QObject *parent = nullptr);

    // AppDataLocation/plugin-packages, separada dos dados dos plugins (AppDataLocation/plugins/<id>).
    // FOURCLIP_PLUGIN_PACKAGES_DIR=<pasta> aponta outra (capturas e testes).
    static QString defaultRoot();

    // Ao abrir o 4clip, antes de PluginRegistry::activateSaved().
    void loadInstalled();
    // Instala um pacote já aberto (de arquivo ou da loja). Erro traduzido; vazio se deu certo.
    QString install(const plugin::packages::PluginPackage &package, plugin::packages::UnsignedPolicy policy);
    QString installedVersion(const QString &pluginId) const;
    QStringList installedPermissions(const QString &pluginId) const;
    // Versão instalada que espera o plugin sair do ar (vazio: nenhuma).
    QString pendingVersion(const QString &pluginId) const { return m_pendingVersions.value(pluginId); }
    const PluginInstallation &installation() const { return m_installation; }

    QVariantList plugins() const;
    ExternalPluginModel *model() const { return m_model; }
    bool allowUnsigned() const;
    void setAllowUnsigned(bool allow);

    // Prévia para o diálogo de confirmação (PackagePreview::toMap).
    Q_INVOKABLE QVariantMap inspectFile(const QUrl &file) const;
    // `previewDigest`: o digest (hex) da prévia que o operador viu. Se o arquivo mudou desde
    // então, recusa: as permissões e a assinatura instaladas seriam outras.
    Q_INVOKABLE bool installFile(const QUrl &file, const QString &previewDigest);
    Q_INVOKABLE bool uninstall(const QString &pluginId);
    // Volta à versão instalada antes da ativa (ex.: a ativa foi recolhida pela loja).
    Q_INVOKABLE bool rollBack(const QString &pluginId);
    Q_INVOKABLE QStringList log(const QString &pluginId) const;

    // O que está no ar mudou: aplica as versões que esperavam o plugin sair do ar.
    void applyPendingVersions();
    // O idioma mudou: os problemas dos instalados são textos traduzidos.
    void retranslate();

signals:
    void changed();
    void allowUnsignedChanged();
    void logChanged(const QString &pluginId);
    void installed(const QString &name);
    void failed(const QString &message);

private:
    PackagePreview::Context contextFor(const QString &pluginId, plugin::packages::UnsignedPolicy policy) const;
    plugin::packages::UnsignedPolicy filePolicy() const;
    QString problemFor(const plugin::packages::InstalledPlugin &installed) const;
    bool isShadowed(const QString &pluginId) const;
    void addNew(const QString &pluginId);
    void scheduleVersion(const QString &pluginId, const QString &version);
    bool applyVersion(const QString &pluginId, const QString &version);
    bool isOnAir(const QString &pluginId) const;
    void refreshProblems();
    bool fail(const QString &message);
    const plugin::packages::InstalledPlugin *find(const QString &pluginId) const;
    QVariantMap describe(const plugin::packages::InstalledPlugin &installed) const;

    QSettings *m_settings;
    PluginRegistry *m_registry;
    InputModel *m_inputs;
    std::function<QList<InputId>()> m_onAir;
    PluginInstallation m_installation;
    ExternalPluginSet *m_set;
    ExternalPluginModel *m_model;
    QList<plugin::packages::InstalledPlugin> m_installed;
    QHash<QString, QString> m_pendingVersions; // id → versão que entra quando sair do ar
};

} // namespace fourclip
