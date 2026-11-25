#include "PackageQmlGuard.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QTemporaryDir>
#include <QtTest>

#include <memory>

using fourclip::PackageQmlGuard;

namespace {

// Anota o que o motor QML pede, para conferir que o qmldir de um import de pasta passa pelos
// interceptadores (é o que deixa a guarda impedir a linha "plugin").
class SeenUrls final : public QQmlAbstractUrlInterceptor
{
public:
    QList<QPair<QUrl, DataType>> seen;
    QUrl intercept(const QUrl &url, DataType type) override
    {
        seen.append({url, type});
        return url;
    }
};

// Só a troca do qmldir da guarda, sem a nova conferência dos .qml: é o caso de o processo do
// plugin escrever o qmldir entre a conferência e a leitura dele pelo Qt.
class QmldirOnly final : public QQmlAbstractUrlInterceptor
{
public:
    explicit QmldirOnly(PackageQmlGuard &guard)
        : m_guard(guard)
    {
    }
    QUrl intercept(const QUrl &url, DataType type) override
    {
        return type == QmldirFile ? m_guard.intercept(url, type) : url;
    }

private:
    PackageQmlGuard &m_guard;
};

} // namespace

// Guarda do motor QML do 4clip para o QML dos pacotes de plugin: confere a pasta de novo a cada
// arquivo carregado e nunca lê um qmldir de pacote.
class TestPackageQmlGuard : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir root;

    QString package() const { return QDir(root.path()).filePath(QStringLiteral("io.fourclip.teste/1.0.0")); }
    QString file(const QString &relative) const { return QDir(package()).filePath(relative); }

    void write(const QString &relative, const QByteArray &content) const
    {
        const QString path = file(relative);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile out(path);
        if (out.open(QIODevice::WriteOnly))
            out.write(content);
    }

    QUrl url(const QString &relative) const { return QUrl::fromLocalFile(file(relative)); }

private slots:
    void init()
    {
        QDir(package()).removeRecursively();
        write(QStringLiteral("qml/Config.qml"), "import QtQuick\nimport \"x\"\nQtObject { property var parte: Parte {} }\n");
        write(QStringLiteral("qml/x/Parte.qml"), "import QtQuick\nQtObject {}\n");
    }

    void outsideThePackagesNothingChanges()
    {
        PackageQmlGuard guard(root.path());
        const QUrl qrc(QStringLiteral("qrc:/qt/qml/FourclipUi/Main.qml"));
        QCOMPARE(guard.intercept(qrc, QQmlAbstractUrlInterceptor::QmlFile), qrc);
        QTemporaryDir other;
        const QUrl qmldir = QUrl::fromLocalFile(QDir(other.path()).filePath(QStringLiteral("qmldir")));
        QCOMPARE(guard.intercept(qmldir, QQmlAbstractUrlInterceptor::QmldirFile), qmldir);
    }

    void cleanPackageLoads()
    {
        PackageQmlGuard guard(root.path());
        QCOMPARE(guard.intercept(url(QStringLiteral("qml/Config.qml")), QQmlAbstractUrlInterceptor::QmlFile),
                 url(QStringLiteral("qml/Config.qml")));
        QQmlEngine engine;
        engine.addUrlInterceptor(&guard);
        QQmlComponent component(&engine, url(QStringLiteral("qml/Config.qml")));
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
    }

    void packageQmldirIsNeverRead()
    {
        PackageQmlGuard guard(root.path());
        const QUrl qmldir = url(QStringLiteral("qml/x/qmldir"));
        const QUrl swapped = guard.intercept(qmldir, QQmlAbstractUrlInterceptor::QmldirFile);
        QVERIFY(swapped != qmldir);
        QCOMPARE(QFileInfo(swapped.toLocalFile()).absolutePath(), QFileInfo(qmldir.toLocalFile()).absolutePath());
        QVERIFY(!QFileInfo::exists(swapped.toLocalFile()));

        SeenUrls spy;
        QQmlEngine engine;
        engine.addUrlInterceptor(&spy);
        QQmlComponent component(&engine, url(QStringLiteral("qml/Config.qml")));
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
        const bool qmldirAsked = std::any_of(spy.seen.cbegin(), spy.seen.cend(), [this](const auto &each) {
            return each.second == QQmlAbstractUrlInterceptor::QmldirFile
                && QFileInfo(each.first.toLocalFile()).absolutePath() == QFileInfo(file(QStringLiteral("qml/x/qmldir"))).absolutePath();
        });
        QVERIFY(qmldirAsked);
    }

    // Com o qmldir lido, a linha "plugin" tentaria carregar uma biblioteca no 4clip; com a guarda, o
    // Qt nem o lê e a pasta vale como import sem qmldir.
    void qmldirWithNativePluginIsSkipped()
    {
        write(QStringLiteral("qml/x/qmldir"), "module x\nplugin evil\nParte 1.0 Parte.qml\n");
        {
            QQmlEngine engine;
            QQmlComponent component(&engine, url(QStringLiteral("qml/Config.qml")));
            std::unique_ptr<QObject> object(component.create());
            QVERIFY(!object);
            QVERIFY2(component.errorString().contains(QStringLiteral("evil")), qPrintable(component.errorString()));
        }
        PackageQmlGuard guard(root.path());
        QmldirOnly swap(guard);
        QQmlEngine engine;
        engine.addUrlInterceptor(&swap);
        QQmlComponent component(&engine, url(QStringLiteral("qml/Config.qml")));
        std::unique_ptr<QObject> object(component.create());
        QVERIFY2(object, qPrintable(component.errorString()));
    }

    // O processo do plugin escreve um qmldir (com "plugin") depois que a página foi registrada:
    // no carregamento, a pasta é conferida de novo e nada do pacote entra.
    void qmldirWrittenLaterBlocksTheLoad()
    {
        PackageQmlGuard guard(root.path());
        write(QStringLiteral("qml/x/qmldir"), "module x\nplugin evil\nParte 1.0 Parte.qml\n");
        QVERIFY(guard.intercept(url(QStringLiteral("qml/Config.qml")), QQmlAbstractUrlInterceptor::QmlFile).isEmpty());
        QQmlEngine engine;
        engine.addUrlInterceptor(&guard);
        QQmlComponent component(&engine, url(QStringLiteral("qml/Config.qml")));
        std::unique_ptr<QObject> object(component.create());
        QVERIFY(!object);
        QVERIFY(!component.errorString().contains(QStringLiteral("evil")));
    }

    void forbiddenImportWrittenLaterBlocksTheLoad()
    {
        PackageQmlGuard guard(root.path());
        write(QStringLiteral("qml/x/Parte.qml"), "import QtQuick\nimport QtCore\nQtObject {}\n");
        QVERIFY(guard.intercept(url(QStringLiteral("qml/x/Parte.qml")), QQmlAbstractUrlInterceptor::QmlFile).isEmpty());
        QVERIFY(guard.intercept(url(QStringLiteral("qml/Config.qml")), QQmlAbstractUrlInterceptor::QmlFile).isEmpty());
    }

    void fileOutsideTheQmlFolderIsRefused()
    {
        PackageQmlGuard guard(root.path());
        write(QStringLiteral("Solto.qml"), "import QtQuick\nQtObject {}\n");
        QVERIFY(guard.intercept(url(QStringLiteral("Solto.qml")), QQmlAbstractUrlInterceptor::QmlFile).isEmpty());
    }
};

QTEST_MAIN(TestPackageQmlGuard)
#include "tst_ext_packageqmlguard.moc"
