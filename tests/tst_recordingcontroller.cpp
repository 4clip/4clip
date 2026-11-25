#include "ProjectSerializer.h"
#include "RecordingController.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

// Gravação: nome do arquivo, formato, qualidade, divisão e pasta.
class TestRecordingController : public QObject
{
    Q_OBJECT

private:
    const QDateTime when{QDate(2026, 11, 16), QTime(18, 2, 35)};
    QTemporaryDir dir;

    RecordingController *make(const QString &preset = QStringLiteral("Culto de domingo"))
    {
        auto *controller = new RecordingController([preset] { return preset; }, [this] { return when; },
                                                   keepChosenMix, this);
        controller->update({{QStringLiteral("folder"), dir.path()}});
        return controller;
    }

private slots:
    void fileNameUsesPresetDateAndTime()
    {
        RecordingSettings settings;
        QCOMPARE(settings.fileName(QStringLiteral("Culto de domingo"), when),
                 QStringLiteral("Culto de domingo_2026-11-16_18-02-35.mp4"));
    }

    void fileNameDropsForbiddenCharacters()
    {
        RecordingSettings settings;
        settings.namePattern = QStringLiteral("{preset} {data}");
        QCOMPARE(settings.fileName(QStringLiteral("Culto: 10/11"), when), QStringLiteral("Culto 10 11 2026-11-16.mp4"));
    }

    // Bug: só o primeiro arquivo era limpo; as partes seguintes (nomeadas pela libobs com o
    // padrão cru) caíam numa subpasta "Culto/".
    void partsUseTheSameCleanPatternAsTheFirstFile()
    {
        RecordingSettings settings;
        settings.namePattern = QStringLiteral("Culto/{data}: {hora}");
        const QString pattern = settings.patternFor(QStringLiteral("X"));
        QVERIFY(!pattern.contains(QLatin1Char('/')));
        QVERIFY(!pattern.contains(QLatin1Char(':')));
        QVERIFY(pattern.contains(QStringLiteral("{data}")));
        QVERIFY(pattern.contains(QStringLiteral("{hora}")));
        QCOMPARE(settings.fileName(QStringLiteral("X"), when),
                 QString(pattern).replace(QStringLiteral("{data}"), QStringLiteral("2026-11-16"))
                     .replace(QStringLiteral("{hora}"), QStringLiteral("18-02-35")) + QStringLiteral(".mp4"));
    }

    void patternOfOnlyForbiddenCharactersBecomesFourclip()
    {
        RecordingSettings settings;
        settings.namePattern = QStringLiteral("///");
        QCOMPARE(settings.patternFor(QString()), QStringLiteral("4clip"));
        QCOMPARE(settings.fileName(QString(), when), QStringLiteral("4clip.mp4"));
    }

    void emptyPatternFallsBackToDefault()
    {
        RecordingSettings settings;
        settings.namePattern = QStringLiteral("   ");
        QVERIFY(settings.fileName(QStringLiteral("X"), when).startsWith(QStringLiteral("X_2026-11-16")));
    }

    void proResAlwaysGoesToMov()
    {
        RecordingSettings settings;
        settings.quality = RecordingSettings::Quality::Edit;
        settings.container = RecordingSettings::Container::Mp4;
        QCOMPARE(settings.extension(), QStringLiteral("mov"));
        QCOMPARE(settings.codec(), RecordingSettings::Codec::ProRes);
    }

    void highQualityUsesAboutFivePointFourGigabytesPerHour()
    {
        RecordingSettings settings;
        QCOMPARE(qRound(settings.gigabytesPerHour() * 10), 55); // 12 Mbps + 160 kbps
    }

    void targetSplitsByTimeAndSize()
    {
        RecordingController *controller = make();
        QString error;
        controller->update({{QStringLiteral("split"), QStringLiteral("time")}, {QStringLiteral("splitMinutes"), 30}});
        QCOMPARE(controller->target(&error).splitSeconds, 30 * 60);
        controller->update({{QStringLiteral("split"), QStringLiteral("size")}, {QStringLiteral("splitGigabytes"), 2}});
        const RecordingTarget target = controller->target(&error);
        QCOMPARE(target.splitMegabytes, 2000);
        QCOMPARE(target.splitSeconds, 0);
        QVERIFY(error.isEmpty());
    }

    void targetNeverOverwritesAnExistingFile()
    {
        RecordingController *controller = make();
        QString error;
        const QString first = controller->target(&error).path;
        QFile file(first);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();

        const QString second = controller->target(&error).path;
        QVERIFY(second != first);
        QVERIFY(second.endsWith(QStringLiteral(" (2).mp4")));
    }

    void targetCarriesCodecAndPatternForTheParts()
    {
        RecordingController *controller = make(QStringLiteral("Santa Ceia"));
        controller->update({{QStringLiteral("quality"), QStringLiteral("hevc")}});
        QString error;
        const RecordingTarget target = controller->target(&error);
        QCOMPARE(target.codec, RecordingTarget::Codec::Hevc);
        QCOMPARE(target.videoKbps, 8000);
        QCOMPARE(target.namePattern, QStringLiteral("Santa Ceia_{data}_{hora}"));
        QCOMPARE(target.folder, dir.path());
    }

    void unusableFolderExplainsWhy()
    {
        RecordingController *controller = make();
        // Pasta dentro de um arquivo comum: não dá para criar em nenhum sistema.
        QFile blocker(dir.filePath(QStringLiteral("arquivo")));
        QVERIFY(blocker.open(QIODevice::WriteOnly));
        blocker.close();
        const QString folder = blocker.fileName() + QStringLiteral("/4clip");
        controller->update({{QStringLiteral("folder"), folder}});
        QString error;
        QVERIFY(controller->target(&error).path.isEmpty());
        QVERIFY(error.contains(folder));
    }

    void emptyFolderMeansDefault()
    {
        RecordingController *controller = make();
        controller->update({{QStringLiteral("folder"), QString()}});
        QCOMPARE(controller->folder(), RecordingController::defaultFolder());
    }

    void settingsSurviveThePreset()
    {
        Project project;
        project.recording.quality = RecordingSettings::Quality::Economy;
        project.recording.container = RecordingSettings::Container::Mov;
        project.recording.split = RecordingSettings::Split::ByTime;
        project.recording.splitMinutes = 15;
        project.recording.folder = QStringLiteral("/Volumes/HD/Cultos");
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &back, &error));
        QCOMPARE(back.recording, project.recording);
    }

    // A gravação escolhe Master ou um bus; preset antigo (sem a chave) e valor inválido: Master.
    void recordingMixSurvivesThePreset()
    {
        Project project;
        project.recording.audioMix = 4;
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &back, &error));
        QCOMPARE(back.recording.audioMix, 4);

        QVariantMap old = project.recording.toMap();
        old.remove(QStringLiteral("audioMix"));
        QCOMPARE(RecordingSettings::fromMap(old).audioMix, AudioMixes::Master);
        old.insert(QStringLiteral("audioMix"), 7);
        QCOMPARE(RecordingSettings::fromMap(old).audioMix, AudioMixes::Master);
        QCOMPARE(RecordingSettings().audioMix, AudioMixes::Master);
    }

    // Program, ISOs do MultiCorder e replay usam a mesma mixagem da gravação.
    void targetAndEncodingsCarryTheChosenMix()
    {
        RecordingController *controller = make();
        controller->update({{QStringLiteral("audioMix"), 2}});
        QString error;
        QCOMPARE(controller->target(&error).audioMix, 2);
        QCOMPARE(controller->programEncoding().audioMix, 2);
        QCOMPARE(controller->isoEncoding().audioMix, 2);
        QCOMPARE(controller->audioMixEffective(), 2);
    }

    void offBusFallsBackToMaster()
    {
        AudioSettings audio; // buses desligados
        RecordingController controller([] { return QStringLiteral("Evento"); }, [this] { return when; },
                                       [&audio](int mix) { return audio.effectiveMix(mix); }, nullptr);
        controller.update({{QStringLiteral("folder"), dir.path()}, {QStringLiteral("audioMix"), 1}});
        QString error;
        QCOMPARE(controller.target(&error).audioMix, AudioMixes::Master);
        QCOMPARE(controller.programEncoding().audioMix, AudioMixes::Master);
        QCOMPARE(controller.isoEncoding().audioMix, AudioMixes::Master);
        QCOMPARE(controller.settings().audioMix, 1); // a escolha fica guardada

        audio.bus(1).active = true;
        QSignalSpy changed(&controller, &RecordingController::changed);
        controller.mixesChanged();
        QCOMPARE(changed.count(), 1);
        QCOMPARE(controller.programEncoding().audioMix, 1);
    }

    void recentListsNewestRecordingsFirst()
    {
        QTemporaryDir own;
        RecordingController *controller = make();
        controller->update({{QStringLiteral("folder"), own.path()}});
        const QDateTime now = QDateTime::currentDateTime();
        const QList<std::pair<const char *, int>> files{
            {"a.mp4", 4}, {"b.mov", 2}, {"c.mp4", 3}, {"d.mp4", 1}, {"notas.txt", 0}}; // horas atrás
        for (const auto &[name, hoursAgo] : files) {
            QFile file(own.filePath(QString::fromLatin1(name)));
            QVERIFY(file.open(QIODevice::WriteOnly));
            QVERIFY(file.setFileTime(now.addSecs(-hoursAgo * 3600), QFileDevice::FileModificationTime));
            file.close();
        }

        QStringList names;
        for (const QVariant &entry : controller->recent())
            names.append(entry.toMap().value(QStringLiteral("name")).toString());

        QCOMPARE(names, (QStringList{QStringLiteral("d.mp4"), QStringLiteral("b.mov"), QStringLiteral("c.mp4")}));
    }

    // Bug: com o disco externo desconectado, o cartão mostrava o espaço do disco interno.
    void missingDriveIsReportedAsUnavailable()
    {
#ifdef Q_OS_WIN
        QSKIP("No Windows uma pasta não fica sem escrita por QFile::setPermissions (só arquivos ficam somente leitura)");
#endif
        QTemporaryDir own;
        const QString locked = own.filePath(QStringLiteral("trancada"));
        QVERIFY(QDir().mkpath(locked));
        QVERIFY(QFile::setPermissions(locked, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        if (QFileInfo(locked).isWritable()) // root (contêiner do Linux) escreve mesmo sem permissão
            QSKIP("A pasta sem permissão de escrita continua gravável para este usuário (root).");
        RecordingController *controller = make();
        controller->update({{QStringLiteral("folder"), locked + QStringLiteral("/Volume/4clip")}});

        QVERIFY(!controller->folderAvailable());
        QCOMPARE(controller->disk().value(QStringLiteral("available")).toBool(), false);
        QVERIFY(!controller->disk().contains(QStringLiteral("hours")));

        QFile::setPermissions(locked, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
    }

    void folderNotCreatedYetIsStillAvailable()
    {
        RecordingController *controller = make();
        controller->update({{QStringLiteral("folder"), dir.filePath(QStringLiteral("ainda/nao/existe"))}});
        QVERIFY(controller->folderAvailable());
        QVERIFY(controller->disk().value(QStringLiteral("available")).toBool());
        QVERIFY(controller->disk().value(QStringLiteral("hours")).toDouble() > 0);
    }
};

QTEST_GUILESS_MAIN(TestRecordingController)
#include "tst_recordingcontroller.moc"
