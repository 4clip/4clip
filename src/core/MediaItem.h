#pragma once

#include <QList>
#include <QString>
#include <QVariantList>

namespace fourclip {

// Um item de uma sequência de mídia (lista/playlist ou página de slides).
struct MediaItem
{
    enum class Type { Image, Video, Audio };

    QString file;
    Type type = Type::Image;
    double imageSeconds = 8.0; // quanto tempo uma imagem fica na tela antes de avançar

    static constexpr double DefaultImageSeconds = 8.0;

    // Tipo pela extensão do arquivo; false se a extensão não é suportada.
    static bool typeOf(const QString &file, Type *type);

    // Itens guardados em Input::settings["items"] como [{file, seconds}].
    static QList<MediaItem> fromSettings(const QVariantList &items);
    static QVariantList toSettings(const QList<MediaItem> &items);
};

} // namespace fourclip
