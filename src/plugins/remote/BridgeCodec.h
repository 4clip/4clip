#pragma once

#include "PluginTypes.h"

#include <QVariantList>
#include <QVariantMap>

// Converte os tipos do contrato (PluginTypes.h) em mapas e listas que atravessam o canal do
// PluginBridge.rep, e de volta. Os mapas vindos do outro processo não são confiáveis: quem
// recebe confere o resultado (ver BridgeRules no 4clip).
namespace fourclip::plugin::bridge {

QVariantMap toMap(const InputRef &input);
InputRef inputFromMap(const QVariantMap &map);
QVariantList toList(const QList<InputRef> &inputs);
QList<InputRef> inputsFromList(const QVariantList &list);

QVariantList toList(const QList<InputId> &ids);
QList<InputId> idsFromList(const QVariantList &list);

QVariantMap toMap(const Action &action);
Action actionFromMap(const QVariantMap &map);

// formQml e tabQml vão como texto: o caminho relativo dentro do pacote ("qml/Aba.qml"). Quem
// recebe (BridgeRules::packageQml) confere e troca pelo arquivo instalado.
QVariantMap toMap(const InputType &type);
InputType inputTypeFromMap(const QVariantMap &map);

// {url, width, height, transparent}. Tamanho ausente: o padrão de WebPage.
QVariantMap toMap(const WebPage &page);
WebPage webPageFromMap(const QVariantMap &map);

} // namespace fourclip::plugin::bridge
