#pragma once

#include "ObsWsResult.h"

#include <QCoreApplication>
#include <QJsonObject>
#include <QJsonValue>

#include <optional>

namespace fourclip {

class ObsWsNames;

// Uma linha achada pelo nome ou uuid, ou a falha para responder.
struct ObsWsFound
{
    int row = -1;
    std::optional<ObsWsResult> failure;
};

// O requestData de um pedido, com as validações do OBS: sem requestData (ou não objeto) → 301;
// campo ausente ou null → 300; tipo errado → 401; texto vazio → 403; número fora da faixa → 402.
// Cada check devolve a falha, ou nullopt quando o campo está bom.
class ObsWsRequestData
{
    Q_DECLARE_TR_FUNCTIONS(ObsWsRequestData)

public:
    explicit ObsWsRequestData(const QJsonValue &requestData = {});

    // Presente e não null.
    bool has(const QString &key) const;
    QJsonValue value(const QString &key) const { return m_data.value(key); }

    std::optional<ObsWsResult> checkString(const QString &key) const;
    std::optional<ObsWsResult> checkBool(const QString &key) const;
    std::optional<ObsWsResult> checkNumber(const QString &key, double min, double max) const;

    // A linha de `names` pelo campo de uuid (se veio; ele vence) ou pelo de nome. Nenhum dos
    // dois → 300; não existe → 600.
    ObsWsFound find(const ObsWsNames &names, const QString &nameKey, const QString &uuidKey) const;

private:
    std::optional<ObsWsResult> checkPresent(const QString &key) const;

    bool m_present = false;
    QJsonObject m_data;
};

} // namespace fourclip
