// Compila cada arquivo QML do módulo FourclipUi. Um erro de compilação em qualquer componente
// (por exemplo, font.pixelSize: 11.5, que espera int) impede o Main.qml de carregar e o app fecha
// sem mostrar janela; nenhum teste de controlador pega isso.

#include <QDirIterator>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QtQml/qqmlextensionplugin.h>
#include <QtTest>

Q_IMPORT_QML_PLUGIN(FourclipUiPlugin)

class TestQmlFiles : public QObject
{
    Q_OBJECT

private slots:
    void everyFileCompiles_data();
    void everyFileCompiles();
};

void TestQmlFiles::everyFileCompiles_data()
{
    QTest::addColumn<QString>("type");
    QDirIterator files(QStringLiteral(":/qt/qml/FourclipUi/qml"), {QStringLiteral("*.qml")}, QDir::Files,
                       QDirIterator::Subdirectories);
    int count = 0;
    while (files.hasNext()) {
        const QString type = files.nextFileInfo().completeBaseName();
        QTest::newRow(qPrintable(type)) << type;
        ++count;
    }
    QVERIFY2(count > 0, "nenhum arquivo QML encontrado no módulo FourclipUi");
}

void TestQmlFiles::everyFileCompiles()
{
    QFETCH(QString, type);
    QQmlEngine engine;
    QQmlComponent component(&engine);
    // Pelo módulo, como o app carrega o Main: os tipos C++ do FourclipUi só resolvem assim.
    component.loadFromModule(u"FourclipUi", type, QQmlComponent::PreferSynchronous);
    QVERIFY2(!component.isError(), qPrintable(component.errorString()));
}

QTEST_MAIN(TestQmlFiles)
#include "tst_qmlfiles.moc"
