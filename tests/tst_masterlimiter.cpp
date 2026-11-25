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

namespace {

// Um preset gravado como JSON, com o bloco de áudio trocado.
Project loadWithAudio(const QJsonValue &audioSettings)
{
    Project project;
    project.name = QStringLiteral("Evento");
    QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(project)).object();
    root.insert(QStringLiteral("audioSettings"), audioSettings);

    Project loaded;
    QString error;
    if (!ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &loaded, &error, nullptr))
        qWarning() << "preset não abriu:" << error;
    return loaded;
}

} // namespace

// Limiter no Master (Configurações › Áudio): o que vai ao motor e o que fica no preset.
class TestMasterLimiter : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    AudioSettingsController *audio = nullptr;

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        audio = new AudioSettingsController(engine, this);
    }

    void cleanup()
    {
        delete audio;
        delete engine;
    }

    void limiterUpdateGoesToEngine()
    {
        QSignalSpy changed(audio, &AudioSettingsController::changed);
        audio->update({{QStringLiteral("limiter"), true}});
        QCOMPARE(changed.count(), 1);
        QCOMPARE(engine->audioSettingsCalls.size(), 1);
        QVERIFY(engine->audioSettingsCalls.last().limiter);
        QCOMPARE(engine->audioSettingsCalls.last().limiterCeilingDb, AudioSettings::DefaultLimiterCeilingDb);
        QVERIFY(audio->settingsMap().value(QStringLiteral("limiter")).toBool());

        audio->update({{QStringLiteral("limiterCeilingDb"), -3.5}});
        QCOMPARE(engine->audioSettingsCalls.size(), 2);
        QCOMPARE(engine->audioSettingsCalls.last().limiterCeilingDb, -3.5);
        QCOMPARE(audio->settingsMap().value(QStringLiteral("limiterCeilingDb")).toDouble(), -3.5);
    }

    void limiterSameValueDoesNothing()
    {
        QSignalSpy changed(audio, &AudioSettingsController::changed);
        audio->update({{QStringLiteral("limiter"), false},
                       {QStringLiteral("limiterCeilingDb"), AudioSettings::DefaultLimiterCeilingDb}});
        QCOMPARE(changed.count(), 0);
        QVERIFY(engine->audioSettingsCalls.isEmpty());
    }

    // Fora da faixa fica no limite; fora do passo de 0,5 vai ao passo mais próximo.
    void limiterCeilingClampedAndSnapped()
    {
        audio->update({{QStringLiteral("limiterCeilingDb"), -9.0}});
        QCOMPARE(audio->settings().limiterCeilingDb, AudioSettings::MinLimiterCeilingDb);
        audio->update({{QStringLiteral("limiterCeilingDb"), 2.0}});
        QCOMPARE(audio->settings().limiterCeilingDb, AudioSettings::MaxLimiterCeilingDb);
        audio->update({{QStringLiteral("limiterCeilingDb"), -1.3}});
        QCOMPARE(audio->settings().limiterCeilingDb, -1.5);
        audio->update({{QStringLiteral("limiterCeilingDb"), -2.2}});
        QCOMPARE(audio->settings().limiterCeilingDb, -2.0);
    }

    void limiterRoundTripInPreset()
    {
        Project project;
        project.name = QStringLiteral("Evento");
        project.audio.limiter = true;
        project.audio.limiterCeilingDb = -4.5;

        Project loaded;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &loaded, &error, nullptr));
        QVERIFY(loaded.audio.limiter);
        QCOMPARE(loaded.audio.limiterCeilingDb, -4.5);
        QCOMPARE(loaded.audio, project.audio);
    }

    // Preset de antes do limiter: desligado e no teto padrão, o som não muda.
    void limiterMissingInOldPresetIsOffAtMinusOne()
    {
        const Project loaded = loadWithAudio(QJsonObject{{QStringLiteral("referenceDb"), -20}});
        QVERIFY(!loaded.audio.limiter);
        QCOMPARE(loaded.audio.limiterCeilingDb, -1.0);
    }

    void limiterWrongTypesInPresetStayInRange()
    {
        const Project loaded = loadWithAudio(QJsonObject{{QStringLiteral("limiter"), QJsonArray{}},
                                                         {QStringLiteral("limiterCeilingDb"), QStringLiteral("alto")}});
        QVERIFY(!loaded.audio.limiter);
        QVERIFY(loaded.audio.limiterCeilingDb >= AudioSettings::MinLimiterCeilingDb);
        QVERIFY(loaded.audio.limiterCeilingDb <= AudioSettings::MaxLimiterCeilingDb);

        const Project low = loadWithAudio(QJsonObject{{QStringLiteral("limiter"), true},
                                                      {QStringLiteral("limiterCeilingDb"), -60}});
        QVERIFY(low.audio.limiter);
        QCOMPARE(low.audio.limiterCeilingDb, AudioSettings::MinLimiterCeilingDb);
    }
};

QTEST_GUILESS_MAIN(TestMasterLimiter)
#include "tst_masterlimiter.moc"
