#include "MemorySecretStore.h"
#include "ProjectSerializer.h"
#include "StreamingController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;

// Destinos de transmissão: limite, validação, chaves fora do preset, alvos para o motor.
class TestStreamingController : public QObject
{
    Q_OBJECT

private:
    MemorySecretStore *secrets = nullptr;
    StreamingController *streaming = nullptr;

    QVariantMap destination(int index) const { return streaming->destinations().at(index).toMap(); }

private slots:
    void init()
    {
        secrets = new MemorySecretStore;
        streaming = new StreamingController(secrets, keepChosenMix, this);
    }

    void cleanup()
    {
        delete streaming;
        delete secrets;
    }

    void acceptsAtMostThreeDestinations()
    {
        for (int i = 0; i < StreamSettings::MaxDestinations; ++i)
            QVERIFY(!streaming->addDestination(QStringLiteral("youtube")).isEmpty());
        QVERIFY(!streaming->canAddDestination());
        QVERIFY(streaming->addDestination(QStringLiteral("youtube")).isEmpty());
        QCOMPARE(streaming->destinations().size(), StreamSettings::MaxDestinations);
    }

    void newDestinationExplainsWhatIsMissing()
    {
        streaming->addDestination(QStringLiteral("custom"));
        QVERIFY(destination(0).value(QStringLiteral("problem")).toString().contains(QStringLiteral("rtmp://")));

        const QString id = destination(0).value(QStringLiteral("id")).toString();
        streaming->updateDestination(id, {{QStringLiteral("server"), QStringLiteral("rtmp://igreja.com/live")}});
        QVERIFY(destination(0).value(QStringLiteral("problem")).toString().contains(QStringLiteral("chave")));

        streaming->setKey(id, QStringLiteral("segredo"));
        QVERIFY(destination(0).value(QStringLiteral("problem")).toString().isEmpty());
        QVERIFY(destination(0).value(QStringLiteral("hasKey")).toBool());
    }

    void keyNeverGoesIntoThePreset()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(id, QStringLiteral("chave-secreta-123"));

        Project project;
        project.streaming = streaming->settings();
        const QByteArray json = ProjectSerializer::toJson(project);

        QVERIFY(!json.contains("chave-secreta-123"));
        QVERIFY(json.contains(id.toUtf8()));
        QCOMPARE(secrets->read(QStringLiteral("stream-key/%1").arg(id)), QStringLiteral("chave-secreta-123"));
    }

    void publicAddressAcceptsOnlyWebUrls_data()
    {
        QTest::addColumn<QString>("typed");
        QTest::addColumn<bool>("accepted");
        QTest::newRow("https") << QStringLiteral("https://www.youtube.com/watch?v=abc") << true;
        QTest::newRow("http") << QStringLiteral("http://igreja.org/ao-vivo") << true;
        QTest::newRow("espaços em volta") << QStringLiteral("  https://igreja.org/ao-vivo ") << true;
        QTest::newRow("sem esquema") << QStringLiteral("igreja.org/ao-vivo") << false;
        QTest::newRow("rtmp") << QStringLiteral("rtmp://igreja.org/live") << false;
        QTest::newRow("javascript") << QStringLiteral("javascript:alert(1)") << false;
        QTest::newRow("arquivo") << QStringLiteral("file:///etc/passwd") << false;
        QTest::newRow("sem host") << QStringLiteral("https://") << false;
        QTest::newRow("espaço no meio") << QStringLiteral("https://igreja.org/ao vivo") << false;
        QTest::newRow("longo demais")
            << QStringLiteral("https://igreja.org/") + QString(StreamDestination::MaxWatchUrlLength, QLatin1Char('a'))
            << false;
    }

    void publicAddressAcceptsOnlyWebUrls()
    {
        QFETCH(QString, typed);
        QFETCH(bool, accepted);
        const QString before = QStringLiteral("https://igreja.org/antes");
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->updateDestination(id, {{QStringLiteral("watchUrl"), before}});

        QCOMPARE(streaming->acceptsWatchUrl(typed), accepted);
        QSignalSpy changed(streaming, &StreamingController::changed);
        streaming->updateDestination(id, {{QStringLiteral("watchUrl"), typed}});

        // Recusado: o endereço anterior fica e nada muda.
        QCOMPARE(destination(0).value(QStringLiteral("watchUrl")).toString(), accepted ? typed.trimmed() : before);
        QCOMPARE(changed.count(), accepted ? 1 : 0);
    }

    void emptyPublicAddressClearsIt()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->updateDestination(id, {{QStringLiteral("watchUrl"), QStringLiteral("https://igreja.org/ao-vivo")}});
        QVERIFY(streaming->acceptsWatchUrl(QString()));
        streaming->updateDestination(id, {{QStringLiteral("watchUrl"), QStringLiteral("  ")}});
        QVERIFY(destination(0).value(QStringLiteral("watchUrl")).toString().isEmpty());
    }

    void publicAddressSurvivesThePresetAndBadOnesAreDropped()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        const QString watchUrl = QStringLiteral("https://igreja.org/ao-vivo");
        streaming->updateDestination(id, {{QStringLiteral("watchUrl"), watchUrl}});
        Project project;
        project.streaming = streaming->settings();
        QByteArray json = ProjectSerializer::toJson(project);

        Project loaded;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(json, &loaded, &error), qPrintable(error));
        QCOMPARE(loaded.streaming.destinations.constFirst().watchUrl, watchUrl);
        QCOMPARE(loaded.streaming.watchUrl(), watchUrl);

        // Um .4clip editado à mão com outro esquema: o endereço é ignorado ao abrir.
        json.replace("https://igreja.org/ao-vivo", "javascript:alert(1)");
        QVERIFY2(ProjectSerializer::fromJson(json, &loaded, &error), qPrintable(error));
        QVERIFY(loaded.streaming.destinations.constFirst().watchUrl.isEmpty());
    }

    void settingsSurviveThePreset()
    {
        const QString id = streaming->addDestination(QStringLiteral("facebook"));
        streaming->updateDestination(id, {{QStringLiteral("quality"), QStringLiteral("economy")},
                                          {QStringLiteral("encoder"), QStringLiteral("software")},
                                          {QStringLiteral("audioKbps"), 128}});
        streaming->setRecordWithStream(true);
        Project project;
        project.streaming = streaming->settings();

        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &back, &error));
        QCOMPARE(back.streaming, project.streaming);
    }

    void removingADestinationForgetsItsKey()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(id, QStringLiteral("x"));
        streaming->removeDestination(id);
        QVERIFY(secrets->read(QStringLiteral("stream-key/%1").arg(id)).isEmpty());
    }

    void idCannotBeChangedFromOutside()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->updateDestination(id, {{QStringLiteral("id"), QStringLiteral("outro")}});
        QCOMPARE(destination(0).value(QStringLiteral("id")).toString(), id);
    }

    void updateWithSameValuesDoesNotNotify()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        QSignalSpy spy(streaming, &StreamingController::changed);
        streaming->updateDestination(id, {{QStringLiteral("quality"), QStringLiteral("high")}});
        QCOMPARE(spy.count(), 0);
    }

    void targetsSkipDisabledDestinations()
    {
        const QString on = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(on, QStringLiteral("k1"));
        const QString off = streaming->addDestination(QStringLiteral("custom")); // sem servidor nem chave
        streaming->updateDestination(off, {{QStringLiteral("enabled"), false}});

        QString error;
        const QList<StreamTarget> targets = streaming->targets(&error);
        QVERIFY(error.isEmpty());
        QCOMPARE(targets.size(), 1);
        QCOMPARE(targets.first().key, QStringLiteral("k1"));
        QCOMPARE(streaming->enabledCount(), 1);
    }

    // Cada destino escolhe Master ou um bus; a escolha vai no preset e no alvo do motor.
    void destinationMixSurvivesThePreset()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        QCOMPARE(destination(0).value(QStringLiteral("audioMix")).toInt(), AudioMixes::Master); // padrão
        streaming->updateDestination(id, {{QStringLiteral("audioMix"), 2}});
        QCOMPARE(destination(0).value(QStringLiteral("audioMix")).toInt(), 2);

        Project project;
        project.streaming = streaming->settings();
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &back, &error));
        QCOMPARE(back.streaming.destinations.first().audioMix, 2);
    }

    // Preset antigo (sem a chave) e valor fora de 0–5 ficam no Master: o som não muda.
    void presetWithoutMixOrInvalidUsesMaster()
    {
        QCOMPARE(StreamDestination::fromMap({{QStringLiteral("service"), QStringLiteral("youtube")}}).audioMix,
                 AudioMixes::Master);
        QCOMPARE(StreamDestination::fromMap({{QStringLiteral("audioMix"), 9}}).audioMix, AudioMixes::Master);
        QCOMPARE(StreamDestination::fromMap({{QStringLiteral("audioMix"), -1}}).audioMix, AudioMixes::Master);
        QCOMPARE(StreamDestination::fromMap({{QStringLiteral("audioMix"), 5}}).audioMix, 5);
    }

    void targetCarriesTheChosenMix()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(id, QStringLiteral("k"));
        streaming->updateDestination(id, {{QStringLiteral("audioMix"), 1}});
        QString error;
        const QList<StreamTarget> targets = streaming->targets(&error);
        QCOMPARE(targets.size(), 1);
        QCOMPARE(targets.first().audioMix, 1);
        QCOMPARE(destination(0).value(QStringLiteral("audioMixEffective")).toInt(), 1);
    }

    // Bus escolhido mas desligado: vai o Master, e a tela sabe disso (audioMixEffective).
    void targetUsesMasterWhenChosenBusIsOff()
    {
        AudioSettings audio; // todos os buses desligados
        StreamingController resolved(secrets, [&audio](int mix) { return audio.effectiveMix(mix); }, nullptr);
        const QString id = resolved.addDestination(QStringLiteral("youtube"));
        resolved.setKey(id, QStringLiteral("k"));
        resolved.updateDestination(id, {{QStringLiteral("audioMix"), 3}});

        QString error;
        QCOMPARE(resolved.targets(&error).first().audioMix, AudioMixes::Master);
        const QVariantMap item = resolved.destinations().first().toMap();
        QCOMPARE(item.value(QStringLiteral("audioMix")).toInt(), 3); // a escolha fica guardada
        QCOMPARE(item.value(QStringLiteral("audioMixEffective")).toInt(), AudioMixes::Master);

        audio.bus(3).active = true;
        QSignalSpy changed(&resolved, &StreamingController::changed);
        resolved.mixesChanged();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(resolved.targets(&error).first().audioMix, 3);
    }

    void chosenMixesCountOnlyEnabledDestinations()
    {
        const QString a = streaming->addDestination(QStringLiteral("youtube"));
        const QString b = streaming->addDestination(QStringLiteral("facebook"));
        streaming->updateDestination(a, {{QStringLiteral("audioMix"), 1}});
        streaming->updateDestination(b, {{QStringLiteral("audioMix"), 2}, {QStringLiteral("enabled"), false}});
        QCOMPARE(streaming->settings().chosenMixes(), QList<int>{1});
    }

    void totalCountsOnlyEnabledDestinations()
    {
        const QString high = streaming->addDestination(QStringLiteral("youtube"));
        const QString eco = streaming->addDestination(QStringLiteral("facebook"));
        streaming->updateDestination(eco, {{QStringLiteral("quality"), QStringLiteral("economy")},
                                           {QStringLiteral("enabled"), false}});
        Q_UNUSED(high)
        QCOMPARE(streaming->totalMegabits(), 6.16);
    }
};

QTEST_GUILESS_MAIN(TestStreamingController)
#include "tst_streamingcontroller.moc"
