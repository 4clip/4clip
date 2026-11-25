#include "PackageQml.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>

using fourclip::PackageQml;

// O QML do pacote de um plugin (carregado no processo do 4clip): só importações permitidas,
// nenhum qmldir, nada fora da pasta qml/.
class TestPackageQml : public QObject
{
    Q_OBJECT

private:
    static void write(const QTemporaryDir &package, const QString &path, const QByteArray &content)
    {
        const QString file = QDir(package.path()).filePath(path);
        QDir().mkpath(QFileInfo(file).absolutePath());
        QFile out(file);
        if (out.open(QIODevice::WriteOnly))
            out.write(content);
    }

private slots:
    void imports_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<bool>("allowed");
        QTest::newRow("QtQuick") << QStringLiteral("import QtQuick") << true;
        QTest::newRow("com versão") << QStringLiteral("import QtQuick.Controls 2.15") << true;
        QTest::newRow("com apelido") << QStringLiteral("import QtQuick.Layouts as L") << true;
        QTest::newRow("FourclipUi") << QStringLiteral("  import FourclipUi") << true;
        QTest::newRow("pasta do pacote") << QStringLiteral("import \"componentes\"") << true;
        QTest::newRow("js do pacote") << QStringLiteral(".import \"util.js\" as Util") << true;
        QTest::newRow("rede") << QStringLiteral("import QtNetwork") << false;
        QTest::newRow("estilo") << QStringLiteral("import QtQuick.Controls.Basic") << false;
        QTest::newRow("labs") << QStringLiteral("import Qt.labs.folderlistmodel") << false;
        QTest::newRow("WebView") << QStringLiteral("import QtWebView") << false;
        QTest::newRow("subir pasta") << QStringLiteral("import \"../fora\"") << false;
        QTest::newRow("absoluto") << QStringLiteral("import \"/Users/x/qml\"") << false;
        QTest::newRow("internet") << QStringLiteral("import \"http://exemplo.com/qml\"") << false;
        QTest::newRow("qrc do 4clip") << QStringLiteral("import \"qrc:/qt/qml/FourclipUi\"") << false;
        QTest::newRow("vazio") << QStringLiteral("import") << false;
    }
    void imports()
    {
        QFETCH(QString, line);
        QFETCH(bool, allowed);
        QCOMPARE(PackageQml::isAllowedImport(line), allowed);
    }

    // Dribles da lista: tab, ';', comentário antes, "import" sozinho na linha e um "/*" dentro do
    // caminho entre aspas (que não pode esconder a linha seguinte).
    void hiddenImportsAreFound_data()
    {
        QTest::addColumn<QString>("source");
        QTest::newRow("tab") << QStringLiteral("import\tQtCore\nItem {}\n");
        QTest::newRow("ponto e vírgula") << QStringLiteral("import QtQuick; import QtCore\nItem {}\n");
        QTest::newRow("comentário antes") << QStringLiteral("/* x */ import Qt.labs.folderlistmodel\nItem {}\n");
        QTest::newRow("comentário de linha") << QStringLiteral("import QtQuick // ok\nimport QtCore // não\n");
        QTest::newRow("quebra de linha") << QStringLiteral("import\nQtCore\nItem {}\n");
        QTest::newRow("aspas com /*") << QStringLiteral("import \"a/*\"\nimport QtCore\nimport \"*/b\"\n");
        QTest::newRow("js") << QStringLiteral(".pragma library\n.import\tQtQuick.LocalStorage as Sql\n");
    }
    void hiddenImportsAreFound()
    {
        QFETCH(QString, source);
        const QStringList statements = PackageQml::importStatements(source);
        QVERIFY(!statements.isEmpty());
        QVERIFY(!std::all_of(statements.cbegin(), statements.cend(), &PackageQml::isAllowedImport));
    }

    void commentedImportIsIgnored()
    {
        const QString source = QStringLiteral("import QtQuick\n// import QtCore\n/* import QtNetwork */\nItem {}\n");
        QCOMPARE(PackageQml::importStatements(source), QStringList{QStringLiteral("import QtQuick")});
    }

    void resolvesOnlyQmlFilesInTheFolder()
    {
        QTemporaryDir package;
        write(package, QStringLiteral("qml/Config.qml"), "import QtQuick\nItem {}\n");
        write(package, QStringLiteral("qml/sub/Aba.qml"), "import QtQuick\nItem {}\n");
        write(package, QStringLiteral("plugin.json"), "{}");
        const PackageQml qml(package.path());
        QVERIFY(qml.problem().isEmpty());
        QVERIFY(!qml.resolve(QStringLiteral("qml/Config.qml")).isEmpty());
        QVERIFY(!qml.resolve(QStringLiteral("qml/sub/Aba.qml")).isEmpty());
        QVERIFY(qml.resolve(QStringLiteral("qml/sub/../../plugin.json")).isEmpty());
        QVERIFY(qml.resolve(QStringLiteral("plugin.json")).isEmpty());
        QVERIFY(qml.resolve(QStringLiteral("qml/Falta.qml")).isEmpty());
        QVERIFY(qml.resolve(QString()).isEmpty());
    }

    // Um qmldir pode carregar biblioteca nativa no 4clip ("plugin x"): nenhum é aceito.
    void qmldirBlocksThePackage()
    {
        QTemporaryDir package;
        write(package, QStringLiteral("qml/Config.qml"), "import QtQuick\nItem {}\n");
        write(package, QStringLiteral("qml/qmldir"), "module X\nplugin x\n");
        const PackageQml qml(package.path());
        QVERIFY(!qml.problem().isEmpty());
        QVERIFY(qml.resolve(QStringLiteral("qml/Config.qml")).isEmpty());
    }

    void forbiddenImportInJavaScriptBlocksThePackage()
    {
        QTemporaryDir package;
        write(package, QStringLiteral("qml/Config.qml"), "import QtQuick\nItem {}\n");
        write(package, QStringLiteral("qml/util.js"), ".pragma library\n.import QtQuick.LocalStorage as Sql\n");
        const PackageQml qml(package.path());
        QVERIFY(qml.problem().contains(QStringLiteral("util.js")));
        QVERIFY(qml.resolve(QStringLiteral("qml/Config.qml")).isEmpty());
    }

    void packageWithoutQmlFolderHasNothing()
    {
        QTemporaryDir package;
        const PackageQml qml(package.path());
        QVERIFY(!qml.problem().isEmpty());
        QVERIFY(qml.resolve(QStringLiteral("qml/Config.qml")).isEmpty());
    }

    void linkLeavingTheFolderIsRefused()
    {
#ifdef Q_OS_WIN
        QSKIP("No Windows o QFile::link cria um atalho .lnk (arquivo comum), não um link simbólico");
#endif
        QTemporaryDir package;
        QTemporaryDir outside;
        write(package, QStringLiteral("qml/Config.qml"), "import QtQuick\nItem {}\n");
        write(outside, QStringLiteral("Fora.qml"), "import QtQuick\nItem {}\n");
        QVERIFY(QFile::link(QDir(outside.path()).filePath(QStringLiteral("Fora.qml")),
                            QDir(package.path()).filePath(QStringLiteral("qml/Fora.qml"))));
        const PackageQml qml(package.path());
        QVERIFY(qml.resolve(QStringLiteral("qml/Fora.qml")).isEmpty());
    }

    // Link de pasta (com um qmldir do outro lado): o iterador não o segue, mas ele é recusado.
    void linkToAFolderBlocksThePackage()
    {
#ifdef Q_OS_WIN
        QSKIP("No Windows o QFile::link cria um atalho .lnk (arquivo comum), não um link simbólico");
#endif
        QTemporaryDir package;
        QTemporaryDir outside;
        write(package, QStringLiteral("qml/Config.qml"), "import QtQuick\nimport \"x\"\nItem {}\n");
        write(outside, QStringLiteral("qmldir"), "module x\nplugin evil\n");
        QVERIFY(QFile::link(outside.path(), QDir(package.path()).filePath(QStringLiteral("qml/x"))));
        const PackageQml qml(package.path());
        QVERIFY(!qml.problem().isEmpty());
        QVERIFY(qml.resolve(QStringLiteral("qml/Config.qml")).isEmpty());
    }

    // A conferência não fica guardada: um qmldir escrito depois do primeiro pedido também barra.
    void qmldirWrittenAfterTheFirstResolveBlocks()
    {
        QTemporaryDir package;
        write(package, QStringLiteral("qml/Config.qml"), "import QtQuick\nItem {}\n");
        const PackageQml qml(package.path());
        QVERIFY(!qml.resolve(QStringLiteral("qml/Config.qml")).isEmpty());
        write(package, QStringLiteral("qml/x/qmldir"), "module x\nplugin evil\n");
        QVERIFY(!qml.problem().isEmpty());
        QVERIFY(qml.resolve(QStringLiteral("qml/Config.qml")).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPackageQml)
#include "tst_ext_packageqml.moc"
