#pragma once

#include <QQmlAbstractUrlInterceptor>
#include <QString>
#include <QUrl>

namespace fourclip {

// Guarda do motor QML do 4clip para o QML dos pacotes de plugin (pasta dos instalados). O processo
// do plugin pode escrever no próprio pacote depois que o HostBridge conferiu a pasta
// (PackageQml): por isso, a cada arquivo .qml ou .js de um pacote que o motor carrega, a pasta é
// conferida de novo, e um qmldir de pacote nunca é lido (com ele, uma linha "plugin" carregaria
// uma biblioteca nativa dentro do 4clip). Fora da pasta dos pacotes, nada muda.
class PackageQmlGuard final : public QQmlAbstractUrlInterceptor
{
public:
    explicit PackageQmlGuard(QString packagesRoot);

    QUrl intercept(const QUrl &url, DataType type) override;

private:
    QUrl withoutQmldir(const QUrl &url) const;
    bool isInsidePackages(const QString &path) const;
    // A pasta do pacote (a que tem qml/) de um arquivo dentro dela; vazio se não está numa qml/.
    QString packageFolderOf(const QString &path) const;

    QString m_root;
    QString m_missingQmldir; // nome aleatório no lugar do qmldir (o processo do plugin não sabe)
};

} // namespace fourclip
