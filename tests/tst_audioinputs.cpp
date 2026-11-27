#include "AudioChannelChecks.h"
#include "AudioInputListModel.h"
#include "AudioInputProbe.h"
#include "AudioInputWatch.h"
#include "AudioModel.h"
#include "AudioSettingsController.h"
#include "FakeEngine.h"
#include "MicrophoneAccess.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

class FakeMicrophoneAccess final : public MicrophoneAccess
{
public:
    using MicrophoneAccess::MicrophoneAccess;
    Status status() const override { return current; }
    void request() override { ++requests; }
    void openSystemSettings() override { ++settingsOpened; }

    Status current = Status::Granted;
    int requests = 0;
    int settingsOpened = 0;
};

} // namespace

// De onde vem o som dos canais (AudioInputWatch: desconectado, não encontrado, sem permissão), a
// escuta dos aparelhos no popover (AudioInputProbe) e os avisos que não bloqueiam
// (AudioChannelChecks: já usado, som duplicado, microfonia).
class TestAudioInputs : public QObject
{
    Q_OBJECT

private:
    static constexpr int PulpitRow = 1;
    static constexpr int DeskRow = 2;
    static inline const QString Mac = QStringLiteral("mac-mic");
    static inline const QString Scarlett = QStringLiteral("scarlett");
    static inline const QString Speakers = QStringLiteral("speakers");

    FakeEngine *engine = nullptr;
    FakeMicrophoneAccess *access = nullptr;
    AudioModel *channels = nullptr;
    AudioSettingsController *settings = nullptr;
    AudioInputWatch *watch = nullptr;
    AudioInputProbe *probe = nullptr;
    AudioChannelChecks *checks = nullptr;

    static AudioChannel channel(const QString &name, const QString &device)
    {
        AudioChannel result;
        result.name = name;
        result.device = device;
        return result;
    }

    static QList<AudioChannel> mixer(const QString &deskDevice)
    {
        AudioChannel master;
        master.name = QStringLiteral("Master");
        master.master = true;
        return {master, channel(QStringLiteral("Púlpito"), DefaultAudioDevice),
                channel(QStringLiteral("Mesa"), deskDevice)};
    }

    int sourceState(int row) const
    {
        return channels->data(channels->index(row), AudioModel::SourceStateRole).toInt();
    }

    QString deviceIdAt(int row) const
    {
        return probe->devices()->data(probe->devices()->index(row), AudioInputListModel::DeviceIdRole).toString();
    }

private slots:
    void init()
    {
        engine = new FakeEngine;
        access = new FakeMicrophoneAccess(engine);
        channels = new AudioModel(engine);
        settings = new AudioSettingsController(engine, engine);
        watch = new AudioInputWatch(engine, channels, access, engine);
        probe = new AudioInputProbe(engine, watch, access, engine);
        checks = new AudioChannelChecks({engine, channels, watch, settings}, engine);
        channels->setChannels(mixer(Scarlett));
    }

    void cleanup() { delete engine; }

    void presentDevicesAreReadyWithTheirNames()
    {
        QCOMPARE(sourceState(DeskRow), int(AudioModel::SourceReady));
        const QModelIndex desk = channels->index(DeskRow);
        QCOMPARE(channels->data(desk, AudioModel::DeviceNameRole).toString(), QStringLiteral("Scarlett 2i2 USB"));
        QCOMPARE(channels->data(desk, AudioModel::DeviceInputsRole).toInt(), 2);
        // "default" mostra o aparelho padrão de agora.
        const QModelIndex pulpit = channels->index(PulpitRow);
        QCOMPARE(channels->data(pulpit, AudioModel::DeviceNameRole).toString(), QStringLiteral("Microfone do MacBook Pro"));
    }

    void deviceFromAnotherComputerIsNotFound()
    {
        QSignalSpy notice(watch, &AudioInputWatch::noticeRaised);
        channels->setChannels(mixer(QStringLiteral("other-mac-usb")));
        QCOMPARE(sourceState(DeskRow), int(AudioModel::SourceNotFound));
        QCOMPARE(notice.count(), 0);
    }

    void unpluggedDeviceIsDisconnectedAndComesBackAlone()
    {
        QSignalSpy notice(watch, &AudioInputWatch::noticeRaised);
        engine->inputDevices.removeLast(); // Scarlett sai
        watch->check();
        QCOMPARE(sourceState(DeskRow), int(AudioModel::SourceDisconnected));
        QCOMPARE(notice.count(), 1);
        QVERIFY(notice.constFirst().constFirst().toString().contains(QStringLiteral("Mesa")));
        QCOMPARE(channels->channel(DeskRow).device, Scarlett); // nunca troca sozinho
        watch->check();
        QCOMPARE(notice.count(), 1); // um aviso por queda

        engine->inputDevices.append({Scarlett, QStringLiteral("Scarlett 2i2 USB"), 2, false, false});
        watch->check();
        QCOMPARE(sourceState(DeskRow), int(AudioModel::SourceReady));
        QCOMPARE(engine->updatedChannels.size(), 1); // só a fonte dele é refeita
        QCOMPARE(engine->updatedChannels.constFirst().device, Scarlett);
    }

    void deniedMicrophoneMarksEveryChannel()
    {
        access->current = MicrophoneAccess::Status::Denied;
        emit access->changed();
        QCOMPARE(sourceState(PulpitRow), int(AudioModel::SourceNoPermission));
        QCOMPARE(sourceState(DeskRow), int(AudioModel::SourceNoPermission));
        QCOMPARE(probe->permission(), int(MicrophoneAccess::Status::Denied));
        probe->openPermissionSettings();
        QCOMPARE(access->settingsOpened, 1);
    }

    void probeListsDefaultThenDevicesAndStopsOnClose()
    {
        probe->open(QString(), QString());
        QCOMPARE(engine->probeCalls.size(), 1);
        QCOMPARE(engine->probeCalls.constFirst(), (QStringList{Mac, Scarlett}));
        QCOMPARE(probe->devices()->rowCount(), 3);
        QCOMPARE(deviceIdAt(0), DefaultAudioDevice);
        QVERIFY(probe->listening());
        probe->close();
        probe->close();
        QCOMPARE(engine->probeStops, 1);
        QVERIFY(!probe->listening());
    }

    void probeKeepsTheMissingDeviceOnTop()
    {
        probe->open(QStringLiteral("gone"), QStringLiteral("UMC404"));
        QCOMPARE(probe->devices()->rowCount(), 4);
        QCOMPARE(deviceIdAt(0), QStringLiteral("gone"));
        const QModelIndex top = probe->devices()->index(0);
        QCOMPARE(probe->devices()->data(top, AudioInputListModel::KindRole).toInt(), int(AudioInputListModel::KindMissing));
        QCOMPARE(probe->devices()->data(top, AudioInputListModel::NameRole).toString(), QStringLiteral("UMC404"));
    }

    void devicesWithSoundRiseAndAreChosen()
    {
        probe->open(QString(), QString());
        emit engine->deviceProbeLevels({{Mac, -70.0}, {Scarlett, -20.0}});
        QCOMPARE(probe->devices()->data(probe->devices()->index(2), AudioInputListModel::HasSoundRole).toBool(), true);
        probe->devices()->sortBySound();
        QCOMPARE(deviceIdAt(0), DefaultAudioDevice); // a padrão fica no topo
        QCOMPARE(deviceIdAt(1), Scarlett);
        QCOMPARE(probe->initialDevice(checks->usedDevices()), Scarlett);
    }

    void withoutSoundTheFirstUnusedIsChosen()
    {
        channels->setChannels(mixer(Mac)); // Mac usado (e o padrão também é o Mac)
        probe->open(QString(), QString());
        QCOMPARE(probe->initialDevice(checks->usedDevices()), Scarlett);
    }

    void withoutDevicesNothingIsChosen()
    {
        engine->inputDevices.clear();
        probe->open(QString(), QString());
        QCOMPARE(probe->deviceCount(), 0);
        QVERIFY(probe->initialDevice(checks->usedDevices()).isEmpty());
    }

    void defaultRowFollowsTheDefaultDeviceLevel()
    {
        probe->open(QString(), QString());
        emit engine->deviceProbeLevels({{Mac, -10.0}});
        QCOMPARE(probe->devices()->data(probe->devices()->index(0), AudioInputListModel::LevelDbRole).toDouble(), -10.0);
    }

    void usedByComparesTheRealDevice()
    {
        // O Púlpito usa "default", que agora é o Mac.
        QCOMPARE(checks->usedBy(Mac, -1), QStringLiteral("Púlpito"));
        QCOMPARE(checks->usedBy(Scarlett, DeskRow), QString());
        QCOMPARE(checks->usedBy(Scarlett, -1), QStringLiteral("Mesa"));
    }

    void sameSourceWarnsOnlyWithMasterOnBoth()
    {
        QCOMPARE(checks->sameSource(Mac, AudioMixes::MasterOnly, -1), QStringLiteral("Púlpito"));
        QVERIFY(checks->sameSource(Mac, AudioMixes::bit(AudioMixes::FirstBus), -1).isEmpty());
        channels->setMixes(PulpitRow, AudioMixes::bit(AudioMixes::FirstBus));
        QVERIFY(checks->sameSource(Mac, AudioMixes::MasterOnly, -1).isEmpty());
    }

    void feedbackRiskNeedsBuiltInMicAndSpeakers()
    {
        QVERIFY(!checks->feedbackRisk(Mac)); // sem monitoramento
        engine->outputDevices = {{Speakers, QStringLiteral("Alto-falantes do MacBook Pro")}};
        AudioSettings audio = settings->settings();
        audio.monitorDevice = Speakers;
        settings->reset(audio);
        QVERIFY(checks->feedbackRisk(Mac));
        QVERIFY(checks->feedbackRisk(DefaultAudioDevice));
        QVERIFY(!checks->feedbackRisk(Scarlett));
    }
};

QTEST_MAIN(TestAudioInputs)
#include "tst_audioinputs.moc"
