#include "AudioSettingsController.h"
#include "ComputerOutputController.h"
#include "FakeEngine.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// "Som neste computador" (ComputerOutputController): padrão da primeira vez conforme o preset,
// a saída padrão do sistema que muda, a escolhida que some, os fones no mesmo dispositivo e a
// escolha guardada neste computador (nunca no preset).
class TestComputerOutput : public QObject
{
    Q_OBJECT

private:
    static inline const QString Speakers = QStringLiteral("speakers");
    static inline const QString Usb = QStringLiteral("usb-1-2");

    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    AudioSettingsController *audio = nullptr;
    QSettings *settings = nullptr;
    DeviceInfo systemDefault{Speakers, QStringLiteral("Alto-falantes")};

    ComputerOutputController *make()
    {
        return new ComputerOutputController({engine, audio, settings, [this] { return systemDefault; }}, engine);
    }

    QList<AudioOutputRoute> lastRoutes() const
    {
        return engine->outputsCalls.isEmpty() ? QList<AudioOutputRoute>() : engine->outputsCalls.constLast();
    }

private slots:
    void init()
    {
        systemDefault = {Speakers, QStringLiteral("Alto-falantes")};
        engine = new FakeEngine;
        engine->outputDevices = {{Speakers, QStringLiteral("Alto-falantes")}, {Usb, QStringLiteral("Interface USB")}};
        audio = new AudioSettingsController(engine, engine);
        settings = new QSettings(dir.filePath(QStringLiteral("computer.ini")), QSettings::IniFormat, engine);
        settings->clear();
    }

    void cleanup() { delete engine; }

    void firstTimeWithoutDeskTurnsOnInTheDefaultOutput()
    {
        ComputerOutputController *output = make();
        QSignalSpy notice(output, &ComputerOutputController::noticeRaised);
        output->projectOpened(false);
        QVERIFY(output->enabled());
        QCOMPARE(lastRoutes(), (QList<AudioOutputRoute>{{AudioMixes::Master, Speakers}}));
        QCOMPARE(output->playingOn(), QStringLiteral("Alto-falantes"));
        QCOMPARE(notice.count(), 1);
    }

    void firstTimeWithDeskAlsoTurnsOnAndWarns()
    {
        ComputerOutputController *output = make();
        QSignalSpy notice(output, &ComputerOutputController::noticeRaised);
        output->projectOpened(true);
        QVERIFY(output->enabled());
        QCOMPARE(lastRoutes(), (QList<AudioOutputRoute>{{AudioMixes::Master, Speakers}}));
        QCOMPARE(notice.count(), 1);
        QVERIFY(notice.first().first().toString().contains(QStringLiteral("microfone")));
    }

    void turnedOffStaysOffOnTheNextPreset()
    {
        ComputerOutputController *output = make();
        output->projectOpened(false);
        output->setEnabled(false);
        QSignalSpy notice(output, &ComputerOutputController::noticeRaised);
        output->projectOpened(false);
        QVERIFY(!output->enabled());
        QVERIFY(lastRoutes().isEmpty());
        QCOMPARE(notice.count(), 0);
    }

    void choiceIsRememberedOnThisComputer()
    {
        ComputerOutputController *output = make();
        output->setEnabled(true);
        output->setDevice(Usb);
        ComputerOutputController *again = make();
        QVERIFY(again->enabled());
        QCOMPARE(again->device(), Usb);
        again->projectOpened(true); // já decidido: o preset não muda
        QVERIFY(again->enabled());
        QCOMPARE(lastRoutes(), (QList<AudioOutputRoute>{{AudioMixes::Master, Usb}}));
    }

    void chosenOutputThatLeavesFallsBackToDefault()
    {
        ComputerOutputController *output = make();
        output->setEnabled(true);
        output->setDevice(Usb);
        QSignalSpy notice(output, &ComputerOutputController::noticeRaised);
        engine->outputDevices.removeLast();
        output->check();
        QCOMPARE(lastRoutes(), (QList<AudioOutputRoute>{{AudioMixes::Master, Speakers}}));
        QCOMPARE(notice.count(), 1);
        QCOMPARE(output->device(), Usb); // volta sozinha quando a interface voltar
    }

    void followsTheSystemDefault()
    {
        ComputerOutputController *output = make();
        output->setEnabled(true);
        QSignalSpy notice(output, &ComputerOutputController::noticeRaised);
        systemDefault = {Usb, QStringLiteral("Interface USB")};
        output->check();
        QCOMPARE(lastRoutes(), (QList<AudioOutputRoute>{{AudioMixes::Master, Usb}}));
        QCOMPARE(notice.count(), 1);
        output->check();
        QCOMPARE(notice.count(), 1); // nada mudou
    }

    void headphonesOnTheSameDeviceWin()
    {
        ComputerOutputController *output = make();
        output->setEnabled(true);
        AudioSettings withHeadphones = audio->settings();
        withHeadphones.headphonesDevice = Speakers;
        audio->reset(withHeadphones);
        QVERIFY(output->sharedWithHeadphones());
        QVERIFY(output->resolvedDevice().isEmpty());
    }

    void turningOffRemovesTheRoute()
    {
        ComputerOutputController *output = make();
        output->setEnabled(true);
        output->setEnabled(false);
        QVERIFY(lastRoutes().isEmpty());
    }
};

QTEST_MAIN(TestComputerOutput)
#include "tst_computeroutput.moc"
