#pragma once

#include <QString>
#include <QStringList>
#include <QUrl>

namespace fourclip {

// O QML que vem dentro de um pacote de plugin (pasta qml/), carregado no processo do 4clip.
// Resolve o caminho que o processo pede e confere, a cada pedido, todos os arquivos da pasta: só
// as importações permitidas (AllowedModules e caminhos relativos dentro da pasta), nenhum qmldir
// (um qmldir pode carregar biblioteca nativa no 4clip com a linha "plugin") e nenhum link, nem de
// pasta. O processo do plugin pode escrever na pasta depois da conferência: por isso o motor QML
// do 4clip passa também pelo PackageQmlGuard, que confere de novo a cada arquivo carregado e
// nunca lê um qmldir de pacote. O que o QML faz em JavaScript (XMLHttpRequest,
// Qt.openUrlExternally) não dá para impedir aqui: fica para a revisão da loja. Ver
// docs/plugins/SISTEMA-DE-PLUGINS.md, "QML do pacote".
class PackageQml
{
public:
    static constexpr qsizetype MaxFileBytes = 512 * 1024;
    static constexpr int MaxFiles = 200;
    static inline const QString Folder = QStringLiteral("qml");
    static inline const QStringList AllowedModules = {QStringLiteral("QtQuick"), QStringLiteral("QtQuick.Controls"),
                                                      QStringLiteral("QtQuick.Layouts"), QStringLiteral("FourclipUi")};

    // `packageFolder`: a pasta da versão instalada (onde está o plugin.json).
    explicit PackageQml(QString packageFolder);

    // Arquivo .qml existente em <pacote>/qml/…, sem "..", sem link para fora; vazio se recusado
    // ou se a pasta tem algum problema (problem()).
    QUrl resolve(const QString &relativePath) const;
    // O primeiro problema da pasta qml/ ("Aba.qml: import QtNetwork"), para o log; vazio se
    // está tudo certo.
    QString problem() const;

    // Uma instrução "import …" (QML) ou ".import …" (JavaScript) permitida.
    static bool isAllowedImport(const QString &line);
    // As instruções de importação de um arquivo QML ou JavaScript, sem comentários, uma por
    // item: "import QtQuick; import QtCore" vira duas; "import" sozinho na linha fica como está
    // (e é recusado).
    static QStringList importStatements(const QString &source);

private:
    static QString scanFile(const QString &path);

    QString m_folder;
};

} // namespace fourclip
