#include "PackageManifestParser.h"

#include "PackageNames.h"
#include "PackageText.h"
#include "ZipEntryName.h"

#include <QJsonArray>
#include <QJsonDocument>

namespace fourclip::plugin::packages {

namespace {

const QString BinFolder = QStringLiteral("bin/");
// Teto de itens por lista: um manifesto legítimo fica muito longe disso.
constexpr qsizetype MaxListItems = 500;

QString text(const QJsonObject &object, const char *key)
{
    return object.value(QLatin1String(key)).toString();
}

// Lista ausente vale como vazia; presente, precisa ser array de objetos com `key` preenchido.
template<typename T>
std::optional<QList<T>> objectList(const QJsonValue &value, const char *key, T (*read)(const QJsonObject &))
{
    if (value.isUndefined())
        return QList<T> {};
    if (!value.isArray() || value.toArray().size() > MaxListItems)
        return std::nullopt;
    QList<T> items;
    for (const QJsonValue &item : value.toArray()) {
        if (!item.isObject() || text(item.toObject(), key).isEmpty())
            return std::nullopt;
        items.append(read(item.toObject()));
    }
    return items;
}

std::optional<QStringList> stringList(const QJsonValue &value)
{
    if (value.isUndefined())
        return QStringList {};
    if (!value.isArray() || value.toArray().size() > MaxListItems)
        return std::nullopt;
    QStringList items;
    for (const QJsonValue &item : value.toArray()) {
        if (!item.isString() || item.toString().isEmpty())
            return std::nullopt;
        items.append(item.toString());
    }
    return items;
}

Event readEvent(const QJsonObject &object)
{
    Event event;
    event.name = text(object, "name");
    event.label = text(object, "label");
    event.when = text(object, "when");
    if (object.contains(QLatin1String("group")))
        event.group = text(object, "group");
    event.example = object.value(QLatin1String("example")).toObject().toVariantMap();
    return event;
}

Action readAction(const QJsonObject &object)
{
    return Action {text(object, "id"), text(object, "label"), text(object, "icon")};
}

InputType readInputType(const QJsonObject &object)
{
    InputType type;
    type.typeId = text(object, "typeId");
    type.name = text(object, "name");
    type.category = text(object, "category");
    type.hint = text(object, "hint");
    return type;
}

bool isSafeExecutablePath(const QString &path)
{
    return path.startsWith(BinFolder) && path.size() > BinFolder.size() && ZipEntryName::isSafe(path)
        && !path.endsWith(QLatin1Char('/'));
}

} // namespace

PackageManifestParser::PackageManifestParser(const QJsonObject &root)
    : m_root(root)
{
}

PackageManifestParser::Result PackageManifestParser::parse(const QByteArray &json)
{
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(json, &error);
    if (error.error != QJsonParseError::NoError || !document.isObject())
        return {std::nullopt, PackageText::tr("O plugin.json do pacote não é um JSON válido.")};
    return PackageManifestParser(document.object()).run();
}

PackageManifestParser::Result PackageManifestParser::run()
{
    if (!readIdentity() || !readApiRange() || !readLists() || !readPlatforms())
        return {std::nullopt, m_error};
    return {m_manifest, {}};
}

bool PackageManifestParser::readIdentity()
{
    m_manifest.id = text(m_root, "id");
    m_manifest.name = text(m_root, "name");
    m_manifest.version = text(m_root, "version");
    m_manifest.vendor = text(m_root, "vendor");
    m_manifest.description = text(m_root, "description");
    if (!PackageNames::isValidId(m_manifest.id))
        return fail(PackageText::tr("O id do plugin é inválido: use domínio reverso, como br.com.exemplo."));
    if (m_manifest.name.trimmed().isEmpty())
        return fail(PackageText::tr("O plugin.json não tem o nome do plugin."));
    if (!PackageNames::isValidVersion(m_manifest.version))
        return fail(PackageText::tr("A versão do plugin é inválida: use o formato 1.2.3."));
    return true;
}

bool PackageManifestParser::readApiRange()
{
    const QJsonValue min = m_root.value(QLatin1String("apiMin"));
    const QJsonValue max = m_root.value(QLatin1String("apiMax"));
    m_manifest.apiMin = min.toInt(0);
    m_manifest.apiMax = max.toInt(0);
    if (!min.isDouble() || !max.isDouble() || m_manifest.apiMin < 1 || m_manifest.apiMin > m_manifest.apiMax)
        return fail(PackageText::tr("A faixa de versões da API do plugin é inválida."));
    return true;
}

bool PackageManifestParser::readLists()
{
    const auto permissions = stringList(m_root.value(QLatin1String("permissions")));
    const auto events = objectList<Event>(m_root.value(QLatin1String("events")), "name", readEvent);
    const auto actions = objectList<Action>(m_root.value(QLatin1String("actions")), "id", readAction);
    const auto types = objectList<InputType>(m_root.value(QLatin1String("inputTypes")), "typeId", readInputType);
    if (!permissions || !events || !actions || !types)
        return fail(PackageText::tr("O plugin.json tem uma lista mal formada (permissões, eventos, ações ou "
                                    "tipos de input)."));
    m_manifest.permissions = *permissions;
    m_manifest.events = *events;
    m_manifest.actions = *actions;
    m_manifest.inputTypes = *types;
    return true;
}

bool PackageManifestParser::readPlatforms()
{
    const QJsonObject platforms = m_root.value(QLatin1String("platforms")).toObject();
    if (platforms.isEmpty())
        return fail(PackageText::tr("O plugin.json não diz o executável de nenhuma plataforma."));
    for (auto it = platforms.constBegin(); it != platforms.constEnd(); ++it) {
        const QString path = it.value().toString();
        if (!isSafeExecutablePath(path))
            return fail(PackageText::tr("O executável da plataforma %1 precisa estar dentro de bin/.").arg(it.key()));
        m_manifest.platforms.insert(it.key(), path);
    }
    return true;
}

bool PackageManifestParser::fail(const QString &message)
{
    m_error = message;
    return false;
}

} // namespace fourclip::plugin::packages
