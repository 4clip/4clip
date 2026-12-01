#pragma once

#include <QSize>
#include <QString>
#include <QStringList>

namespace fourclip {

struct Input;

// Resolução pedida à câmera (settings["resolution"]), como o formato do dispositivo no vMix.
// "auto" = a melhor que o dispositivo oferece (o padrão do plugin). Mudar recria a fonte: a
// câmera reabre. O plugin recusa uma resolução que o aparelho não aceita (tela preta), então a
// que vai de fato é `effective`, conferida com a lista do aparelho (Engine::cameraResolutions).
namespace CameraResolution {

QString key();
QString automatic();
// As que o 4clip sabe pedir, sem "auto", da maior para a menor.
QStringList known();
// Ausente ou desconhecida: automática.
QString of(const Input &input);
// "1920x1080" → 1920×1080; automática ou desconhecida → QSize().
QSize size(const QString &id);
// A que vai ao plugin: `id` se o aparelho a aceita (`supported`), senão a automática.
QString effective(const QString &id, const QStringList &supported);
// Uma das conhecidas que o aparelho aceita, a mais perto de `target` (o tamanho do canvas): a
// igual; senão a maior abaixo dela; senão a menor acima. Nenhuma aceita: a automática. É a
// "automática" do Windows, onde o padrão do aparelho costuma ser lento (1080p a 5 quadros).
QString closestTo(QSize target, const QStringList &supported);

} // namespace CameraResolution

} // namespace fourclip
