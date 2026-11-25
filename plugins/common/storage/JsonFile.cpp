#include "JsonFile.h"

#include "PluginCommonLogging.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>

namespace fourclip::plugincommon {

JsonFile::JsonFile(QString path)
    : m_path(std::move(path))
{
}

bool JsonFile::exists() const
{
    return QFileInfo::exists(m_path);
}

std::optional<QJsonObject> JsonFile::read() const
{
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return std::nullopt;
    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (!document.isObject()) {
        qCWarning(lcPluginCommon) << "cache ilegível:" << m_path << error.errorString();
        return std::nullopt;
    }
    return document.object();
}

bool JsonFile::write(const QJsonObject &object) const
{
    if (!QDir().mkpath(QFileInfo(m_path).absolutePath()))
        return false;
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly)) {
        qCWarning(lcPluginCommon) << "não foi possível gravar" << m_path << file.errorString();
        return false;
    }
    file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
    return file.commit();
}

bool JsonFile::remove() const
{
    return !exists() || QFile::remove(m_path);
}

} // namespace fourclip::plugincommon
