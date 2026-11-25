#pragma once

#include <QObject>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Arquivo de avisos de terceiros que o build põe no pacote (cmake/ThirdPartyNotices.cmake):
// licenças, avisos de copyright e a oferta do código-fonte da GPL. QML `ThirdPartyNotices`
// (botão "Licenças de terceiros" do Sobre); quem abre o arquivo é o sistema.
class ThirdPartyNotices : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Vazio quando o pacote não tem o arquivo (build fora do macOS).
    Q_PROPERTY(QUrl url READ url CONSTANT)
    Q_PROPERTY(bool available READ available CONSTANT)

public:
    explicit ThirdPartyNotices(QObject *parent = nullptr);
    // Procura ao lado do executável: Contents/Resources no .app do macOS.
    ThirdPartyNotices(const QString &applicationDir, QObject *parent);

    // FOURCLIP_THIRD_PARTY_NOTICES_NAME do CMake, passado na compilação.
    static QString fileName();
    // Caminho do arquivo para o executável em `applicationDir`, ou vazio se ele não existe.
    static QString locate(const QString &applicationDir);

    QUrl url() const { return m_url; }
    bool available() const { return !m_url.isEmpty(); }

private:
    QUrl m_url;
};

} // namespace fourclip
