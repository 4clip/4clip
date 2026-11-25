#pragma once

#include "UpdateNetwork.h"

#include <QPointer>

class QNetworkAccessManager;

namespace fourclip {

// UpdateNetwork pelo QNetworkAccessManager: segue redirecionamentos só para https (o GitHub manda
// os downloads de releases para outro servidor), identifica-se só com "4clip/<versão> (<sistema>)".
class QtUpdateNetwork : public UpdateNetwork
{
public:
    explicit QtUpdateNetwork(QNetworkAccessManager *network);

    UpdateTransfer *fetch(const QUrl &url, qint64 maxBytes, QObject *parent) override;
    UpdateTransfer *download(const QUrl &url, const QString &filePath, qint64 maxBytes, QObject *parent) override;

private:
    QPointer<QNetworkAccessManager> m_network;
};

} // namespace fourclip
