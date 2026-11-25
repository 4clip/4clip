#include "CloudTestRig.h"
#include "GoogleAccountController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::CloudRig;

namespace {

constexpr int NetworkWaitMs = 10000;

} // namespace

// Opções do envio pela tela (App.cloudSettings): só os campos dados mudam, o segredo nunca vai
// para o QSettings, a pasta do Drive vira o destino, o "Testar conexão" e os NOTIFY só quando o
// valor muda.
class TestCloudSettings : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<CloudRig> rig;

    QString problemHere() const
    {
        return rig->setup->destinationProblems().value(rig->setup->settings().destinationId).toString();
    }

private slots:
    void init()
    {
        rig = std::make_unique<CloudRig>();
        rig->createController();
        rig->configure(rig->cloudSettings());
    }

    void cleanup() { rig.reset(); }

    void updateChangesOnlyTheGivenFields()
    {
        QSignalSpy changed(rig->setup.get(), &CloudSettingsController::settingsChanged);
        rig->setup->update({{QStringLiteral("bandwidthKbps"), 5000},
            {QStringLiteral("s3"), QVariantMap {{QStringLiteral("prefix"), QStringLiteral("{preset}")}}}});
        QCOMPARE(changed.size(), 1);
        const CloudSettings &settings = rig->setup->settings();
        QCOMPARE(settings.bandwidthKbps, 5000);
        QCOMPARE(settings.s3.prefix, QStringLiteral("{preset}"));
        QCOMPARE(settings.s3.bucket, rig->server.bucket); // o resto do S3 ficou
        QVERIFY(rig->setup->hasS3Secret());
        QVERIFY(!rig->settings->allKeys().join(QLatin1Char(' ')).contains(QStringLiteral("secret")));
        rig->setup->update({{QStringLiteral("bandwidthKbps"), 5000}});
        QCOMPARE(changed.size(), 1); // nada mudou
        rig->setup->update({{QStringLiteral("destination"), QStringLiteral("ftp")},
            {QStringLiteral("bandwidthKbps"), -3}, {QStringLiteral("deleteLocalDays"), 0}});
        QCOMPARE(rig->setup->settings().destinationId, QStringLiteral("s3"));
        QCOMPARE(rig->setup->settings().bandwidthKbps, 0);
        QCOMPARE(rig->setup->settings().deleteLocal.days, 1);
    }

    // NOTIFY só quando o valor muda: o limite de banda não mexe no estado, no que falta nem no
    // destino (o resultado do "Testar conexão" fica); trocar o segredo muda o destino, e só
    // apagar muda hasS3Secret e o que falta.
    void notifiesOnlyWhatChanged()
    {
        QSignalSpy status(rig->controller.get(), &CloudUploadController::statusChanged);
        QSignalSpy problems(rig->setup.get(), &CloudSettingsController::destinationProblemsChanged);
        QSignalSpy destination(rig->setup.get(), &CloudSettingsController::destinationChanged);
        QSignalSpy secret(rig->setup.get(), &CloudSettingsController::secretChanged);
        rig->setup->update({{QStringLiteral("bandwidthKbps"), 5000}});
        QCOMPARE(status.size(), 0);
        QCOMPARE(problems.size(), 0);
        QCOMPARE(destination.size(), 0);

        QVERIFY(rig->setup->saveS3Secret(QStringLiteral("outro segredo")));
        QCOMPARE(destination.size(), 1);
        QCOMPARE(secret.size(), 0);
        QCOMPARE(problems.size(), 0);

        QVERIFY(rig->setup->saveS3Secret({}));
        QCOMPARE(secret.size(), 1);
        QCOMPARE(problems.size(), 1);
        QCOMPARE(status.size(), 0);
    }

    void choosingADriveFolderMakesTheDriveTheDestination()
    {
        rig->setup->chooseDriveFolder(QStringLiteral("pasta1"), QStringLiteral("Gravações"));
        QCOMPARE(rig->setup->settings().destinationId, QStringLiteral("drive"));
        QCOMPARE(rig->setup->settings().drive.folderName, QStringLiteral("Gravações"));
        QVERIFY(!rig->setup->google()->available()); // sem client ID nos testes
        QVERIFY(!rig->setup->google()->unavailableReason().isEmpty());
        QVERIFY(!problemHere().isEmpty());
    }

    void testConnectionReportsThroughTheProperty()
    {
        QSignalSpy testing(rig->setup.get(), &CloudSettingsController::testingChanged);
        QSignalSpy tested(rig->setup.get(), &CloudSettingsController::connectionTested);
        rig->setup->testConnection();
        QVERIFY(rig->setup->testing());
        QTRY_COMPARE_WITH_TIMEOUT(tested.size(), 1, NetworkWaitMs);
        QVERIFY(tested.first().first().toBool());
        QVERIFY(!rig->setup->testing());
        QCOMPARE(testing.size(), 2);
    }
};

QTEST_GUILESS_MAIN(TestCloudSettings)
#include "tst_cloudsettings.moc"
