#pragma once

#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>

// Respostas de exemplo no formato da API do Meu Hinário, para os testes.
namespace fourclip::meuhinario::samples {

inline QJsonObject hymnJson(int id, int number, int hymnalId, const QString &name,
    const QString &updatedAt = QStringLiteral("2026-01-10T12:00:00.000000Z"))
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("name"), name},
        {QStringLiteral("number"), number},
        {QStringLiteral("position"), QJsonValue()},
        {QStringLiteral("lyric"), QStringLiteral("Primeira linha\nSegunda linha\n\n*Refrão")},
        {QStringLiteral("hymnal"), QJsonObject{{QStringLiteral("id"), hymnalId}, {QStringLiteral("name"), QStringLiteral("Harpa")}}},
        {QStringLiteral("is_favorite"), false},
        {QStringLiteral("is_personal"), false},
        {QStringLiteral("updated_at"), updatedAt},
    };
}

inline QJsonObject hymnalJson(int id, const QString &name, int hymnsCount = 0)
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("name"), name},
        {QStringLiteral("title"), name + QStringLiteral(" completa")},
        {QStringLiteral("user_id"), QJsonValue()},
        {QStringLiteral("hymns_count"), hymnsCount},
    };
}

inline QJsonObject settingJson(int id, bool hasImage, const QString &updatedAt = QStringLiteral("2026-02-01T08:00:00.000000Z"))
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("name"), QStringLiteral("Config %1").arg(id)},
        {QStringLiteral("lyric_color"), QStringLiteral("#ffffff")},
        {QStringLiteral("chorus_lyric_color"), QStringLiteral("#dfd209")},
        {QStringLiteral("path_bg_img"), hasImage ? QStringLiteral("/storage/bg.png") : QString()},
        {QStringLiteral("font_size"), 563}, // "Letra pequena": 80 px em 1920
        {QStringLiteral("default"), id == 1},
        {QStringLiteral("present_primary_screen"), false},
        {QStringLiteral("updated_at"), updatedAt},
        {QStringLiteral("appearance"), QJsonValue()},
        {QStringLiteral("lines_per_slide"), 2},
        {QStringLiteral("theme_font"), QStringLiteral("full_page")},
        {QStringLiteral("has_background_image"), hasImage},
    };
}

inline QJsonObject packageJson(int hymnalId, const QJsonArray &hymns, const QString &checksum)
{
    QJsonObject hymnal = hymnalJson(hymnalId, QStringLiteral("Harpa"));
    hymnal.insert(QStringLiteral("updated_at"), QStringLiteral("2026-03-01T00:00:00.000000Z"));
    return {{QStringLiteral("data"), QJsonObject{
        {QStringLiteral("hymnal"), hymnal},
        {QStringLiteral("hymns"), hymns},
        {QStringLiteral("checksum"), checksum},
        {QStringLiteral("generated_at"), QStringLiteral("2026-03-02T00:00:00.000000Z")},
    }}};
}

inline QJsonObject dataList(const QJsonArray &items)
{
    return {{QStringLiteral("data"), items}};
}

inline QByteArray pngBytes()
{
    return QByteArray("\x89PNG\r\n\x1a\n", 8) + QByteArray(16, 'x');
}

} // namespace fourclip::meuhinario::samples
