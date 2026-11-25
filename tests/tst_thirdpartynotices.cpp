#include "ThirdPartyNotices.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

class TestThirdPartyNotices : public QObject
{
    Q_OBJECT

private:
    static void touch(const QString &path)
    {
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("avisos\n");
    }

private slots:
    // 4clip.app/Contents/MacOS/4clip acha 4clip.app/Contents/Resources/THIRD-PARTY-NOTICES.txt.
    void findsTheFileInTheBundleResources()
    {
        QTemporaryDir root;
        const QString macos = root.filePath(QStringLiteral("4clip.app/Contents/MacOS"));
        const QString file = root.filePath(QStringLiteral("4clip.app/Contents/Resources/THIRD-PARTY-NOTICES.txt"));
        touch(file);
        QVERIFY(QDir().mkpath(macos));

        const ThirdPartyNotices notices(macos, nullptr);
        QVERIFY(notices.available());
        QCOMPARE(notices.url(), QUrl::fromLocalFile(QFileInfo(file).canonicalFilePath()));
    }

    void findsTheFileNextToTheExecutable()
    {
        QTemporaryDir root;
        touch(root.filePath(ThirdPartyNotices::fileName()));
        QVERIFY(!ThirdPartyNotices::locate(root.path()).isEmpty());
    }

    void unavailableWithoutTheFile()
    {
        QTemporaryDir root;
        const ThirdPartyNotices notices(root.path(), nullptr);
        QVERIFY(!notices.available());
        QVERIFY(notices.url().isEmpty());
    }

    // Uma pasta com o nome do arquivo não conta como avisos.
    void ignoresADirectoryWithTheSameName()
    {
        QTemporaryDir root;
        QVERIFY(QDir(root.path()).mkdir(ThirdPartyNotices::fileName()));
        QVERIFY(ThirdPartyNotices::locate(root.path()).isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestThirdPartyNotices)
#include "tst_thirdpartynotices.moc"
