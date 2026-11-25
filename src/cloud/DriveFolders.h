#pragma once

#include "CloudDestination.h"
#include "DriveClient.h"
#include "GoogleApp.h"

#include <QList>
#include <QObject>

namespace fourclip {

struct DriveFolder
{
    QString id;
    QString name;

    bool operator==(const DriveFolder &) const = default;
};

// Pastas do Google Drive para o operador escolher o destino. Com o escopo drive.file o 4clip só
// vê as pastas que ele mesmo criou, então a tela oferece criar uma ("4clip", por exemplo).
class DriveFolders : public QObject
{
    Q_OBJECT

public:
    static constexpr int PageSize = 100;

    using Listed = std::function<void(const QList<DriveFolder> &, const CloudResult &)>;
    using Created = std::function<void(const DriveFolder &, const CloudResult &)>;

    DriveFolders(QNetworkAccessManager *network, AccessTokenSource *tokens, const GoogleEndpoints &endpoints,
        QObject *parent = nullptr);

    // Pastas visíveis ao 4clip, fora da lixeira, em ordem de nome (até PageSize).
    void list(Listed done);
    // Cria uma pasta na raiz do Drive.
    void create(const QString &name, Created done);

private:
    QUrl filesUrl(const QUrlQuery &query) const;

    DriveClient m_client;
    QUrl m_api;
};

} // namespace fourclip
