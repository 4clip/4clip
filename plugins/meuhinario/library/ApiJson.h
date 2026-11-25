#pragma once

#include "LibraryTypes.h"

#include <QJsonArray>
#include <QJsonObject>

#include <functional>

// Conversões entre o JSON da API do Meu Hinário e os tipos do plugin. O mesmo formato serve ao
// cache em disco (toJson), para que um arquivo do cache e uma resposta da API se leiam igual.
// Entrada inválida nunca derruba: campo ausente ou fora de faixa vira o padrão, e item sem id
// (id <= 0) é descartado pelas funções de lista.
namespace fourclip::meuhinario::ApiJson {

Hymnal hymnalFromJson(const QJsonObject &object);
QJsonObject toJson(const Hymnal &hymnal);

Hymn hymnFromJson(const QJsonObject &object);
QJsonObject toJson(const Hymn &hymn);

// Aparência padrão do Meu Hinário (defaultAppearance de appearance.ts) para cada estilo.
Appearance defaultAppearance(PresentationSetting::Style style);
Appearance appearanceFromJson(const QJsonObject &object, const Appearance &fallback);
QJsonObject toJson(const Appearance &appearance);

// backgroundImageFile não é lido nem escrito: é caminho local, quem preenche é o LibraryStore.
PresentationSetting settingFromJson(const QJsonObject &object);
QJsonObject toJson(const PresentationSetting &setting);

HymnalPackage packageFromJson(const QJsonObject &object);
QJsonObject toJson(const HymnalPackage &package);

HymnPage hymnPageFromJson(const QJsonObject &object);

Account accountFromJson(const QJsonObject &object);
QJsonObject toJson(const Account &account);

DeviceCode deviceCodeFromJson(const QJsonObject &object);
DeviceGrant deviceGrantFromJson(const QJsonObject &object);

QDateTime dateFromJson(const QJsonValue &value);
QString dateToJson(const QDateTime &date);

// Lista de itens com id válido (> 0); os demais são descartados.
template<typename T>
QList<T> listFromJson(const QJsonArray &array, const std::function<T(const QJsonObject &)> &parse)
{
    QList<T> items;
    for (const QJsonValue &value : array) {
        T item = parse(value.toObject());
        if (item.id > 0)
            items.append(item);
    }
    return items;
}

template<typename T>
QJsonArray toJsonArray(const QList<T> &items)
{
    QJsonArray array;
    for (const T &item : items)
        array.append(toJson(item));
    return array;
}

} // namespace fourclip::meuhinario::ApiJson
