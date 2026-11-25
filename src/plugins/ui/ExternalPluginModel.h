#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Os plugins instalados de pacote para o QML (cartões de Configurações › Plugins), a partir das
// linhas de ExternalPluginsController::plugins(). sync() compara com o que já está aqui e só
// avisa os papéis que mudaram: o cartão de um plugin que reinicia continua o mesmo (registro
// aberto e diálogo de desinstalar não fecham a cada mudança de estado do processo).
class ExternalPluginModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    // Papéis com o nome da chave de ExternalPluginsController::plugins(), exceto pluginId ("id"),
    // processState ("state") e pluginDescription ("description"), que no QML colidiriam com o
    // id, o state de um Item e a description do SettingsCard.
    enum Role {
        PluginIdRole = Qt::UserRole + 1,
        NameRole,
        VersionRole,
        VendorRole,
        DescriptionRole,
        PermissionsRole,
        SignedRole,
        KeyIdRole,
        ProblemRole,
        ActiveRole,
        ProcessStateRole,
        RestartsRole,
        FailureReasonRole,
        VersionsRole,
        PreviousVersionRole,
        PendingVersionRole,
    };

    explicit ExternalPluginModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return int(m_rows.size()); }

    void sync(const QVariantList &rows);

signals:
    void countChanged();

private:
    static QString idOf(const QVariantMap &row);
    void removeMissing(const QStringList &ids);
    bool keepsOrder(const QStringList &ids) const;
    void mergeInOrder(const QVariantList &rows);
    void replaceAll(const QVariantList &rows);
    void update(int row, const QVariantMap &next);

    QList<QVariantMap> m_rows;
};

} // namespace fourclip
