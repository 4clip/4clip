#pragma once

#include "VersionListModel.h"

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

namespace fourclip::plugin {
class PluginHost;
}

namespace fourclip::biblia {

class BibleStore;
class ReadingHub;
class VersionDownloads;

// Versões da Bíblia para a página de configurações, o seletor de versão e o cartão "Baixar":
// a lista do servidor com o estado de cada uma, as baixadas, o espaço usado e se a lista é a
// última gravada (sem internet). Atualizar uma versão baixada (ou remover a que está sendo lida)
// fica bloqueado enquanto um input Bíblia está no ar ou no preview (updateBlocked,
// removeBlockedVersion): nada muda o texto no ar sem o operador, e o PluginHost::inputsOnAir
// conta o preview junto. O host não avisa quando isso muda, então é conferido a cada segundo (e
// só avisa o QML quando muda de fato).
class VersionsPanel : public QObject
{
    Q_OBJECT
    Q_PROPERTY(fourclip::biblia::VersionListModel *versions READ versions CONSTANT)
    // As baixadas, para o seletor de versão: [{id, name, abbreviation}].
    Q_PROPERTY(QVariantList installed READ installed NOTIFY changed)
    Q_PROPERTY(int installedCount READ installedCount NOTIFY changed)
    Q_PROPERTY(QString diskUsage READ diskUsage NOTIFY changed)
    Q_PROPERTY(bool catalogOffline READ catalogOffline NOTIFY changed)
    Q_PROPERTY(bool updateBlocked READ updateBlocked NOTIFY changed)
    // A versão da leitura enquanto updateBlocked (não pode ser removida agora); vazio se nenhuma.
    Q_PROPERTY(QString removeBlockedVersion READ removeBlockedVersion NOTIFY changed)

public:
    static constexpr int OnAirCheckMs = 1000;

    VersionsPanel(VersionDownloads *downloads, const BibleStore *store, plugin::PluginHost *host, const ReadingHub *hub,
        QObject *parent = nullptr);

    VersionListModel *versions() const { return m_versions; }
    QVariantList installed() const { return m_installed; }
    int installedCount() const { return int(m_installed.size()); }
    QString diskUsage() const { return m_diskUsage; }
    bool catalogOffline() const { return m_catalogOffline; }
    bool updateBlocked() const { return m_updateBlocked; }
    QString removeBlockedVersion() const { return m_removeBlocked; }

    // false: atualização bloqueada (no ar).
    Q_INVOKABLE bool download(const QString &id);
    // false: baixando, não instalada ou a versão da leitura com a Bíblia no ar.
    Q_INVOKABLE bool remove(const QString &id);
    Q_INVOKABLE void refresh();
    // O idioma mudou: refaz os textos (erros, tamanhos).
    void retranslate() { rebuild(); }

signals:
    void changed();

private:
    void rebuild();
    void checkOnAir();
    QList<VersionListModel::Row> rows() const;
    QString sizeText(qint64 bytes) const;

    VersionDownloads *m_downloads = nullptr;
    const BibleStore *m_store = nullptr;
    plugin::PluginHost *m_host = nullptr;
    const ReadingHub *m_hub = nullptr;
    VersionListModel *m_versions = nullptr;
    QTimer m_onAir;
    QVariantList m_installed;
    QString m_diskUsage;
    bool m_catalogOffline = false;
    bool m_updateBlocked = false;
    QString m_removeBlocked;
};

} // namespace fourclip::biblia
