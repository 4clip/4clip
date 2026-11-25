#pragma once

#include "StorePluginDetails.h"

#include <QVariantMap>

#include <functional>

namespace fourclip {

// Detalhes de um plugin da loja como mapa para a página do plugin na tela. As permissões
// ganham o texto em linguagem simples do 4clip (a loja manda só a justificativa).
namespace StoreDetailsView {

// {id, name, summary, description, icon, category, publisher, publisherSite, verified,
//  howTo: [{title, text}], permissions: [{permission, text, reason}], fourclipMin, platforms,
//  requirements, screenshots: [{url, caption}], versions: [{version, releasedAt, channel, notes,
//  recalled}], latestVersion, size}
QVariantMap toMap(const store::StorePluginDetails &details, const std::function<QUrl(const QUrl &)> &resolveUrl);

} // namespace StoreDetailsView

} // namespace fourclip
