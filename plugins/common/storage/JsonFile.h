#pragma once

#include <QJsonObject>
#include <QString>

#include <optional>

namespace fourclip::plugincommon {

// Um arquivo JSON do cache. Escreve de forma atômica (QSaveFile): se o 4clip fechar no meio,
// fica a versão anterior inteira, nunca um arquivo pela metade.
class JsonFile
{
public:
    explicit JsonFile(QString path);

    QString path() const { return m_path; }
    bool exists() const;
    // std::nullopt se não existe ou não é um objeto JSON válido.
    std::optional<QJsonObject> read() const;
    bool write(const QJsonObject &object) const;
    bool remove() const;

private:
    QString m_path;
};

} // namespace fourclip::plugincommon
