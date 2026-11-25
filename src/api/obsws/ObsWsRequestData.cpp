#include "ObsWsRequestData.h"

#include "ObsWsNames.h"

namespace fourclip {

ObsWsRequestData::ObsWsRequestData(const QJsonValue &requestData)
    : m_present(requestData.isObject())
    , m_data(requestData.toObject())
{
}

bool ObsWsRequestData::has(const QString &key) const
{
    const QJsonValue found = m_data.value(key);
    return !found.isUndefined() && !found.isNull();
}

std::optional<ObsWsResult> ObsWsRequestData::checkPresent(const QString &key) const
{
    if (!m_present)
        return ObsWsResult::failure(ObsWs::RequestStatus::MissingRequestData,
                                    tr("O pedido precisa de requestData (um objeto)."));
    if (!has(key))
        return ObsWsResult::failure(ObsWs::RequestStatus::MissingRequestField, tr("Falta o campo %1.").arg(key));
    return std::nullopt;
}

std::optional<ObsWsResult> ObsWsRequestData::checkString(const QString &key) const
{
    if (auto missing = checkPresent(key))
        return missing;
    if (!value(key).isString())
        return ObsWsResult::failure(ObsWs::RequestStatus::InvalidRequestFieldType,
                                    tr("O campo %1 precisa ser texto.").arg(key));
    if (value(key).toString().isEmpty())
        return ObsWsResult::failure(ObsWs::RequestStatus::RequestFieldEmpty, tr("O campo %1 está vazio.").arg(key));
    return std::nullopt;
}

std::optional<ObsWsResult> ObsWsRequestData::checkBool(const QString &key) const
{
    if (auto missing = checkPresent(key))
        return missing;
    if (!value(key).isBool())
        return ObsWsResult::failure(ObsWs::RequestStatus::InvalidRequestFieldType,
                                    tr("O campo %1 precisa ser true ou false.").arg(key));
    return std::nullopt;
}

std::optional<ObsWsResult> ObsWsRequestData::checkNumber(const QString &key, double min, double max) const
{
    if (auto missing = checkPresent(key))
        return missing;
    if (!value(key).isDouble())
        return ObsWsResult::failure(ObsWs::RequestStatus::InvalidRequestFieldType,
                                    tr("O campo %1 precisa ser um número.").arg(key));
    const double number = value(key).toDouble();
    if (number < min || number > max)
        return ObsWsResult::failure(ObsWs::RequestStatus::RequestFieldOutOfRange,
                                    tr("O campo %1 precisa estar entre %2 e %3.").arg(key).arg(min).arg(max));
    return std::nullopt;
}

ObsWsFound ObsWsRequestData::find(const ObsWsNames &names, const QString &nameKey, const QString &uuidKey) const
{
    if (m_present && !has(nameKey) && !has(uuidKey))
        return {-1, ObsWsResult::failure(ObsWs::RequestStatus::MissingRequestField,
                                         tr("Falta o campo %1 ou %2.").arg(nameKey, uuidKey))};
    const QString &key = has(uuidKey) ? uuidKey : nameKey;
    if (auto invalid = checkString(key))
        return {-1, invalid};
    const QString text = value(key).toString();
    const int row = key == uuidKey ? names.find({}, text) : names.find(text, {});
    if (row < 0)
        return {-1, ObsWsResult::failure(ObsWs::RequestStatus::ResourceNotFound, tr("Não existe: %1").arg(text))};
    return {row, std::nullopt};
}

} // namespace fourclip
