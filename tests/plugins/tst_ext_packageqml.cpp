#include "PackageQml.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

using take::PackageQml;

// O QML do pacote de um plugin (carregado no processo do Take): só importações permitidas,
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
        QTest::newRow("TakeUi") << QStringLiteral("  import TakeUi") << true;
        QTest::newRow("pasta do pacote") << QStringLiteral("import \"componentes\"") << true;
        QTest::newRow("js do pacote") << QStringLiteral(".import \"util.js\" as Util") << true;
        QTest::newRow("rede") << QStringLiteral("import QtNetwork") << false;
        QTest::newRow("estilo") << QStringLiteral("import QtQuick.Controls.Basic") << false;
        QTest::newRow("labs") << QStringLiteral("import Qt.labs.folderlistmodel") << false;
        QTest::newRow("WebView") << QStringLiteral("import QtWebView") << false;
        QTest::newRow("subir pasta") << QStringLiteral("import \"../fora\"") << false;
        QTest::newRow("absoluto") << QStringLiteral("import \"/Users/x/qml\"") << false;
        QTest::newRow("internet") << QStringLiteral("import \"http://exemplo.com/qml\"") << false;
        QTest::newRow("qrc do Take") << QStringLiteral("import \"qrc:/qt/qml/TakeUi\"") << false;
        QTest::newRow("vazio") << QStringLiteral("import") << false;
    }
    void imports()
    {
        QFETCH(QString, line);
        QFETCH(bool, allowed);
        QCOMPARE(PackageQml::isAllowedImport(line), allowed);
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

    // Um qmldir pode carregar biblioteca nativa no Take ("plugin x"): nenhum é aceito.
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
        QTemporaryDir package;
        QTemporaryDir outside;
        write(package, QStringLiteral("qml/Config.qml"), "import QtQuick\nItem {}\n");
        write(outside, QStringLiteral("Fora.qml"), "import QtQuick\nItem {}\n");
        QVERIFY(QFile::link(QDir(outside.path()).filePath(QStringLiteral("Fora.qml")),
                            QDir(package.path()).filePath(QStringLiteral("qml/Fora.qml"))));
        const PackageQml qml(package.path());
        QVERIFY(qml.resolve(QStringLiteral("qml/Fora.qml")).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestPackageQml)
#include "tst_ext_packageqml.moc"
