#include "AudioChannelNames.h"
#include "AudioChannelsController.h"
#include "AudioInputWatch.h"
#include "AudioModel.h"
#include "AudioRouting.h"
#include "AudioSettingsController.h"
#include "FakeEngine.h"
#include "ProjectSerializer.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Criar, editar e remover canais do mixer (AudioChannelsController): limite, mudo no ar, nome
// sugerido, nome repetido, troca de aparelho, remover e desfazer; o id estável do canal no motor
// e no roteamento; presets antigos sem id.
class TestAudioChannels : public QObject
{
    Q_OBJECT

private:
    static constexpr int MasterRow = 0;
    static constexpr int PulpitRow = 1;
    static constexpr int DeskRow = 2;
    static inline const QString Mac = QStringLiteral("mac-mic");
    static inline const QString Scarlett = QStringLiteral("scarlett");

    FakeEngine *engine = nullptr;
    AudioModel *channels = nullptr;
    AudioSettingsController *settings = nullptr;
    AudioRouting *routing = nullptr;
    AudioInputWatch *inputs = nullptr;
    AudioChannelsController *controller = nullptr;

    static AudioChannel channel(const QString &name, const QString &device)
    {
        AudioChannel result;
        result.name = name;
        result.device = device;
        return result;
    }

    static QList<AudioChannel> mixer()
    {
        AudioChannel master;
        master.name = QStringLiteral("Master");
        master.master = true;
        return {master, channel(QStringLiteral("Púlpito"), Mac), channel(QStringLiteral("Mesa de som"), Scarlett)};
    }

    void fill(int count)
    {
        while (AudioChannels::sourceCount(channels->channels()) < count)
            controller->add(Scarlett, QStringLiteral("Extra"), AudioMixes::MasterOnly);
    }

private slots:
    void init()
    {
        engine = new FakeEngine;
        channels = new AudioModel(engine);
        settings = new AudioSettingsController(engine, engine);
        routing = new AudioRouting(engine, channels, settings, engine);
        inputs = new AudioInputWatch(engine, channels, nullptr, engine);
        controller = new AudioChannelsController(engine, channels, inputs, engine);
        channels->setChannels(mixer());
        QObject::connect(channels, &AudioModel::volumeChanged, engine, &Engine::setAudioVolume);
    }

    void cleanup() { delete engine; }

    void addPutsTheChannelAtTheEndAndInTheEngine()
    {
        const int row = controller->add(Scarlett, QStringLiteral("  Violão  "), AudioMixes::MasterOnly);
        QCOMPARE(row, 3);
        QCOMPARE(channels->rowCount(), 4);
        const AudioChannel added = channels->channel(row);
        QCOMPARE(added.name, QStringLiteral("Violão"));
        QCOMPARE(added.device, Scarlett);
        QCOMPARE(added.id, 3); // os do preset ficaram com 0, 1 e 2
        QCOMPARE(added.volumeDb, 0.0);
        QVERIFY(!added.muted);
        QCOMPARE(engine->addedChannels.size(), 1);
        QCOMPARE(engine->addedChannels.constFirst().id, added.id);
        // O roteamento manda o que vale do canal novo pelo id dele.
        QCOMPARE(engine->mixesCalls.constLast(), qMakePair(added.id, int(AudioMixes::MasterOnly)));
    }

    void addWithoutNameUsesTheSuggestion()
    {
        inputs->check();
        const QString expected = controller->suggestedName(Mac);
        const int row = controller->add(Mac, QString(), AudioMixes::MasterOnly);
        QCOMPARE(channels->channel(row).name, expected);
        QVERIFY(expected.startsWith(QStringLiteral("Microfone do")));
    }

    void addIsRefusedWithoutDeviceOrAtTheLimit()
    {
        QCOMPARE(controller->add(QString(), QStringLiteral("X"), AudioMixes::MasterOnly), -1);
        fill(MaxAudioChannels);
        QVERIFY(!controller->canAdd());
        QCOMPARE(controller->add(Scarlett, QStringLiteral("Demais"), AudioMixes::MasterOnly), -1);
        QCOMPARE(AudioChannels::sourceCount(channels->channels()), MaxAudioChannels);
    }

    void canAddChangesWithTheCount()
    {
        fill(MaxAudioChannels - 1);
        QSignalSpy count(controller, &AudioChannelsController::countChanged);
        controller->add(Scarlett, QStringLiteral("Último"), AudioMixes::MasterOnly);
        QVERIFY(count.count() >= 1);
        QVERIFY(!controller->canAdd());
        controller->remove(channels->rowCount() - 1);
        QVERIFY(controller->canAdd());
    }

    void addOnAirEntersMutedWithNotice()
    {
        QSignalSpy notice(controller, &AudioChannelsController::noticeRaised);
        controller->setOnAir(true);
        const int row = controller->add(Scarlett, QStringLiteral("Louvor"), AudioMixes::MasterOnly);
        QVERIFY(channels->channel(row).muted);
        QVERIFY(engine->addedChannels.constFirst().muted);
        QCOMPARE(notice.count(), 1);
        QVERIFY(notice.constFirst().constFirst().toString().contains(QStringLiteral("Louvor")));
    }

    void onAirNotifiesOnlyOnChange()
    {
        QSignalSpy changed(controller, &AudioChannelsController::onAirChanged);
        controller->setOnAir(false);
        controller->setOnAir(true);
        controller->setOnAir(true);
        QCOMPARE(changed.count(), 1);
    }

    void renameCleansAndIgnoresInvalid()
    {
        controller->rename(PulpitRow, QStringLiteral("  Pregador com um nome bem comprido demais  "));
        QCOMPARE(channels->channel(PulpitRow).name.size(), AudioChannelNames::MaxLength);
        controller->rename(PulpitRow, QStringLiteral("   "));
        QVERIFY(!channels->channel(PulpitRow).name.trimmed().isEmpty());
        controller->rename(MasterRow, QStringLiteral("Outro"));
        QCOMPARE(channels->channel(MasterRow).name, QStringLiteral("Master"));
        controller->rename(99, QStringLiteral("Nada"));
        // Renomear não refaz a fonte: o som não corta.
        QVERIFY(engine->updatedChannels.isEmpty());
    }

    void setDeviceRebuildsOnlyThatChannel()
    {
        channels->setVolume(PulpitRow, -6.0);
        controller->setDevice(PulpitRow, Scarlett);
        QCOMPARE(channels->channel(PulpitRow).device, Scarlett);
        QCOMPARE(engine->updatedChannels.size(), 1);
        QCOMPARE(engine->updatedChannels.constFirst().id, channels->idAt(PulpitRow));
        QCOMPARE(engine->updatedChannels.constFirst().volumeDb, -6.0); // volume e envio ficam
        controller->setDevice(PulpitRow, Scarlett); // o mesmo: nada
        controller->setDevice(MasterRow, Scarlett); // o Master não tem aparelho
        controller->setDevice(DeskRow, QString());
        QCOMPARE(engine->updatedChannels.size(), 1);
    }

    void removeAndUndoRestoreTheSameChannel()
    {
        channels->setVolume(PulpitRow, -12.0);
        channels->setMuted(PulpitRow, true);
        routing->toggle(PulpitRow, QStringLiteral("M")); // fora do Master
        const AudioChannel before = channels->channel(PulpitRow);

        QSignalSpy undo(controller, &AudioChannelsController::undoChanged);
        controller->remove(PulpitRow);
        QCOMPARE(channels->rowCount(), 2);
        QCOMPARE(engine->removedChannels, QList<AudioChannelId>{before.id});
        QVERIFY(controller->canUndo());
        QCOMPARE(controller->removedName(), before.name);

        controller->undoRemove();
        QVERIFY(!controller->canUndo());
        QCOMPARE(undo.count(), 2);
        const AudioChannel after = channels->channel(PulpitRow);
        QCOMPARE(after.id, before.id);
        QCOMPARE(after.name, before.name);
        QCOMPARE(after.device, before.device);
        QCOMPARE(after.volumeDb, -12.0);
        QVERIFY(after.muted);
        QCOMPARE(after.mixes, before.mixes);
        QCOMPARE(engine->addedChannels.constLast().id, before.id);
    }

    void masterIsNeverRemoved()
    {
        controller->remove(MasterRow);
        QCOMPARE(channels->rowCount(), 3);
        QVERIFY(!controller->canUndo());
    }

    void lastChannelCanBeRemoved()
    {
        controller->remove(DeskRow);
        controller->remove(PulpitRow);
        QCOMPARE(channels->rowCount(), 1);
        QVERIFY(controller->canAdd());
    }

    void idsAreNeverReused()
    {
        const AudioChannelId desk = channels->idAt(DeskRow);
        controller->remove(DeskRow);
        const int row = controller->add(Scarlett, QStringLiteral("Novo"), AudioMixes::MasterOnly);
        QVERIFY(channels->idAt(row) != desk);
        // O Desfazer ainda devolve o canal removido com o id dele.
        controller->undoRemove();
        QCOMPARE(channels->rowOf(desk), DeskRow);
    }

    void openingAnotherPresetForgetsTheUndo()
    {
        controller->remove(DeskRow);
        channels->setChannels(mixer());
        QVERIFY(!controller->canUndo());
    }

    void volumeAfterRemovalGoesToTheRightChannel()
    {
        const AudioChannelId desk = channels->idAt(DeskRow);
        controller->remove(PulpitRow);
        channels->setVolume(channels->rowOf(desk), -3.0);
        QCOMPARE(engine->volumeCalls.constLast(), qMakePair(desk, -3.0));
    }

    void levelsArriveByChannelId()
    {
        const AudioChannelId desk = channels->idAt(DeskRow);
        controller->remove(PulpitRow);
        channels->setLevels(desk, -20.0, -21.0);
        const QModelIndex index = channels->index(channels->rowOf(desk));
        QCOMPARE(channels->data(index, AudioModel::LevelLeftRole).toDouble(), -20.0);
    }

    // O motor manda um lote a cada 50 ms mesmo em silêncio: nível repetido não avisa o QML.
    void repeatedLevelsDoNotNotify()
    {
        const AudioChannelId desk = channels->idAt(DeskRow);
        channels->setLevels(desk, -60.0, -60.0);
        QSignalSpy changed(channels, &QAbstractItemModel::dataChanged);
        channels->setLevels(desk, -60.0, -60.0);
        channels->setLevels(desk, -60.0, -59.82); // arredonda para -60,0 dB
        QCOMPARE(changed.count(), 0);
        channels->setLevels(desk, -60.0, -40.0);
        QCOMPARE(changed.count(), 1);
        channels->setLevels(desk, -60.0, -40.15); // mesmo degrau de 0,5 dB
        QCOMPARE(changed.count(), 1);
    }

    void audibleOnAirNeedsSoundMasterAndNoMute()
    {
        channels->setLevels(channels->idAt(PulpitRow), -20.0, -20.0);
        QVERIFY(!controller->isAudibleOnAir(PulpitRow)); // nada no ar
        controller->setOnAir(true);
        QVERIFY(controller->isAudibleOnAir(PulpitRow));
        QVERIFY(!controller->isAudibleOnAir(DeskRow)); // calado
        channels->setMuted(PulpitRow, true);
        QVERIFY(!controller->isAudibleOnAir(PulpitRow));
        channels->setMuted(PulpitRow, false);
        routing->toggle(PulpitRow, QStringLiteral("M"));
        QVERIFY(!controller->isAudibleOnAir(PulpitRow)); // fora do Master
        QVERIFY(!controller->isAudibleOnAir(MasterRow));
    }

    void suggestedNamesFollowTheDevice()
    {
        inputs->check();
        QCOMPARE(controller->suggestedName(QStringLiteral("unknown-usb")), QStringLiteral("Mesa de som 2"));
        QList<AudioChannel> none;
        QCOMPARE(AudioChannelNames::suggested({false, 2}, none), QStringLiteral("Mesa de som"));
        QCOMPARE(AudioChannelNames::suggested({false, 1}, none), QStringLiteral("Microfone 1"));
        none.append(channel(QStringLiteral("microfone 1"), Mac));
        QCOMPARE(AudioChannelNames::suggested({false, 1}, none), QStringLiteral("Microfone 2"));
        const QString builtIn = AudioChannelNames::suggested({true, 1}, {});
        QVERIFY(builtIn.startsWith(QStringLiteral("Microfone do")));
    }

    void duplicateNameWarnsButIgnoresTheSameChannel()
    {
        QCOMPARE(controller->duplicateName(QStringLiteral(" púlpito "), DeskRow), QStringLiteral("Púlpito"));
        QVERIFY(controller->duplicateName(QStringLiteral("Púlpito"), PulpitRow).isEmpty());
        QVERIFY(controller->duplicateName(QStringLiteral("Violão"), -1).isEmpty());
    }

    void legacyPresetGetsIdsInStripOrder()
    {
        QJsonArray audio;
        audio.append(QJsonObject{{QStringLiteral("name"), QStringLiteral("Master")}, {QStringLiteral("master"), true}});
        audio.append(QJsonObject{{QStringLiteral("name"), QStringLiteral("Mic")}, {QStringLiteral("device"), Mac}});
        audio.append(QJsonObject{{QStringLiteral("name"), QStringLiteral("Mesa")}, {QStringLiteral("device"), Mac}});
        Project original;
        QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(original)).object();
        root.insert(QStringLiteral("audio"), audio);
        Project project;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &project, &error), qPrintable(error));
        QCOMPARE(project.audioChannels.size(), 3);
        for (int row = 0; row < 3; ++row)
            QCOMPARE(project.audioChannels.at(row).id, row);
    }

    void idsSurviveSaveAndRepeatedIdsAreFixed()
    {
        Project original;
        original.audioChannels = mixer();
        original.audioChannels[0].id = 7;
        original.audioChannels[1].id = 3;
        original.audioChannels[2].id = 3; // editado à mão: repetido
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(original), &back, &error));
        QCOMPARE(back.audioChannels.at(0).id, 7);
        QCOMPARE(back.audioChannels.at(1).id, 3);
        QCOMPARE(back.audioChannels.at(2).id, 8);
    }
};

QTEST_MAIN(TestAudioChannels)
#include "tst_audiochannels.moc"
