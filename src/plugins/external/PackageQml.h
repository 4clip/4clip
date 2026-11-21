#pragma once

#include <QString>
#include <QStringList>
#include <QUrl>

#include <optional>

namespace take {

// O QML que vem dentro de um pacote de plugin (pasta qml/), carregado no processo do Take.
// Resolve o caminho que o processo pede e confere, uma vez, todos os arquivos da pasta: só as
// importações permitidas (AllowedModules e caminhos relativos dentro da pasta) e nenhum qmldir
// (um qmldir pode carregar biblioteca nativa no Take com a linha "plugin"). O que o QML faz em
// JavaScript (XMLHttpRequest, Qt.openUrlExternally) não dá para impedir aqui: fica para a
// revisão da loja. Ver docs/plugins/SISTEMA-DE-PLUGINS.md, "QML do pacote".
class PackageQml
{
public:
    static constexpr qsizetype MaxFileBytes = 512 * 1024;
    static constexpr int MaxFiles = 200;
    static inline const QString Folder = QStringLiteral("qml");
    static inline const QStringList AllowedModules = {QStringLiteral("QtQuick"), QStringLiteral("QtQuick.Controls"),
                                                      QStringLiteral("QtQuick.Layouts"), QStringLiteral("TakeUi")};

    // `packageFolder`: a pasta da versão instalada (onde está o plugin.json).
    explicit PackageQml(QString packageFolder);

    // Arquivo .qml existente em <pacote>/qml/…, sem "..", sem link para fora; vazio se recusado
    // ou se a pasta tem algum problema (problem()).
    QUrl resolve(const QString &relativePath) const;
    // O primeiro problema da pasta qml/ ("Aba.qml: import QtNetwork"), para o log; vazio se
    // está tudo certo.
    QString problem() const;

    // Uma linha "import …" (QML) ou ".import …" (JavaScript) permitida.
    static bool isAllowedImport(const QString &line);

private:
    QString scan() const;
    static QString scanFile(const QString &path);

    QString m_folder;
    mutable std::optional<QString> m_problem; // calculado na primeira vez
};

} // namespace take
