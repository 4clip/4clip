#include "MediaPaths.h"
#include "MediaRelocation.h"
#include "MissingMedia.h"
#include "PresetFiles.h"
#include "ProjectSerializer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

namespace {

Input fileInput(InputId id, InputKind::Value kind, const QString &file)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Input %1").arg(id);
    input.kind = kind;
    input.settings = {{QStringLiteral("file"), file}};
    return input;
}

Input listInput(InputId id, const QStringList &files)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Lista");
    input.kind = InputKind::List;
    QVariantList items;
    for (const QString &file : files)
        items.append(QVariantMap{{QStringLiteral("file"), file}, {QStringLiteral("seconds"), 5}});
    input.settings = {{QStringLiteral("items"), items}, {QStringLiteral("loop"), true}};
    return input;
}

QString itemFile(const Input &input, int index)
{
    return input.settings.value(QStringLiteral("items")).toList().at(index).toMap().value(QStringLiteral("file")).toString();
}

} // namespace

// Localizar… (troca de caminho e busca dos outros faltando) e caminhos relativos no .4clip.
class TestMediaRelocation : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> dir;

    QString touch(const QString &relative, const QByteArray &bytes = QByteArrayLiteral("x"))
    {
        const QString path = dir->filePath(relative);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return {};
        file.write(bytes);
        return path;
    }
    QString gone(const QString &relative) const { return dir->filePath(relative); }

private slots:
    void init() { dir = std::make_unique<QTemporaryDir>(); }

    void filesOfCoversEveryFileField()
    {
        const QList<Input> inputs{fileInput(1, InputKind::Image, QStringLiteral("/a/logo.png")),
                                  fileInput(2, InputKind::Video, QStringLiteral("/a/abertura.mp4")),
                                  fileInput(3, InputKind::Slides, QStringLiteral("/a/aviso.pdf")),
                                  listInput(4, {QStringLiteral("/a/1.jpg"), QStringLiteral("/a/abertura.mp4")})};
        QCOMPARE(MediaPaths::filesOf(inputs),
                 (QStringList{QStringLiteral("/a/logo.png"), QStringLiteral("/a/abertura.mp4"),
                              QStringLiteral("/a/aviso.pdf"), QStringLiteral("/a/1.jpg")}));
    }

    void applyChangesEveryInputKindAndListItem()
    {
        const QString old = QStringLiteral("/old/abertura.mp4");
        QList<Input> inputs{fileInput(1, InputKind::Image, QStringLiteral("/old/logo.png")),
                            fileInput(2, InputKind::Video, old), fileInput(3, InputKind::Slides, QStringLiteral("/old/a.pdf")),
                            listInput(4, {QStringLiteral("/old/1.jpg"), old})};
        const QList<Relocation> moves{{old, QStringLiteral("/new/abertura.mp4")},
                                      {QStringLiteral("/old/logo.png"), QStringLiteral("/new/logo.png")},
                                      {QStringLiteral("/old/a.pdf"), QStringLiteral("/new/a.pdf")},
                                      {QStringLiteral("/old/1.jpg"), QStringLiteral("/new/1.jpg")}};

        QCOMPARE(MediaRelocation::apply(inputs, moves), (QList<InputId>{1, 2, 3, 4}));
        QCOMPARE(inputs[0].settings.value(QStringLiteral("file")).toString(), QStringLiteral("/new/logo.png"));
        QCOMPARE(inputs[1].settings.value(QStringLiteral("file")).toString(), QStringLiteral("/new/abertura.mp4"));
        QCOMPARE(inputs[2].settings.value(QStringLiteral("file")).toString(), QStringLiteral("/new/a.pdf"));
        QCOMPARE(itemFile(inputs[3], 0), QStringLiteral("/new/1.jpg"));
        QCOMPARE(itemFile(inputs[3], 1), QStringLiteral("/new/abertura.mp4"));
        QCOMPARE(inputs[3].settings.value(QStringLiteral("loop")).toBool(), true); // o resto fica
    }

    void applyWithAnotherNameRenamesTheDetail()
    {
        Input image = fileInput(1, InputKind::Image, QStringLiteral("/old/logo.png"));
        image.detail = QStringLiteral("Imagem · logo.png");
        Input list = listInput(2, {QStringLiteral("/old/logo.png")});
        list.detail = QStringLiteral("Lista · 1 item");
        QList<Input> inputs{image, list};

        MediaRelocation::apply(inputs, {{QStringLiteral("/old/logo.png"), QStringLiteral("/new/logo-nova.png")}});
        QCOMPARE(inputs[0].detail, QStringLiteral("Imagem · logo-nova.png"));
        QCOMPARE(inputs[1].detail, QStringLiteral("Lista · 1 item"));
    }

    void applyLeavesOtherInputsAlone()
    {
        QList<Input> inputs{fileInput(1, InputKind::Image, QStringLiteral("/a/x.png")), Input{}};
        QVERIFY(MediaRelocation::apply(inputs, {{QStringLiteral("/b/y.png"), QStringLiteral("/c/y.png")}}).isEmpty());
        QCOMPARE(inputs[0].settings.value(QStringLiteral("file")).toString(), QStringLiteral("/a/x.png"));
    }

    void compareValidatesTheChosenFile()
    {
        const QString video = touch(QStringLiteral("novo/abertura.mp4"));
        const QString other = touch(QStringLiteral("novo/outro.mov"));
        const QString image = touch(QStringLiteral("novo/logo.png"));
        const QString pdf = touch(QStringLiteral("novo/aviso.pdf"));
        const QString song = touch(QStringLiteral("novo/hino.mp3"));
        QCOMPARE(MediaRelocation::compare(QStringLiteral("/x/abertura.mp4"), video), MediaRelocation::Match::Same);
        QCOMPARE(MediaRelocation::compare(QStringLiteral("/x/abertura.mp4"), other), MediaRelocation::Match::OtherName);
        QCOMPARE(MediaRelocation::compare(QStringLiteral("/x/abertura.mp4"), song), MediaRelocation::Match::OtherName);
        QCOMPARE(MediaRelocation::compare(QStringLiteral("/x/abertura.mp4"), image), MediaRelocation::Match::OtherType);
        QCOMPARE(MediaRelocation::compare(QStringLiteral("/x/aviso.pdf"), pdf), MediaRelocation::Match::Same);
        QCOMPARE(MediaRelocation::compare(QStringLiteral("/x/aviso.pdf"), image), MediaRelocation::Match::OtherType);
        QCOMPARE(MediaRelocation::compare(QStringLiteral("/x/a.mp4"), gone(QStringLiteral("nada.mp4"))),
                 MediaRelocation::Match::Missing);
        QCOMPARE(MediaRelocation::compare(QStringLiteral("/x/a.mp4"), dir->path()), MediaRelocation::Match::Missing);
    }

    void planFindsOthersWithTheSameNameInTheNewFolder()
    {
        const QString video = touch(QStringLiteral("Pendrive/abertura.mp4"));
        const QString logo = touch(QStringLiteral("Pendrive/logo.png"));
        const QList<Input> inputs{fileInput(1, InputKind::Video, gone(QStringLiteral("Antes/abertura.mp4"))),
                                  fileInput(2, InputKind::Image, gone(QStringLiteral("Outra/logo.png"))),
                                  fileInput(3, InputKind::Image, gone(QStringLiteral("Antes/sumiu.png")))};

        const QList<Relocation> plan = MediaRelocation::plan(inputs, {gone(QStringLiteral("Antes/abertura.mp4")), video});
        QCOMPARE(plan.size(), 2);
        QCOMPARE(plan.at(0).to, video);
        QCOMPARE(plan.at(1), (Relocation{gone(QStringLiteral("Outra/logo.png")), logo}));
    }

    // Dois logo.png diferentes (a/ e b/): achar o de a/ não pode dar o mesmo arquivo para b/.
    void planDoesNotGiveTheSameNameFromAnotherFolder()
    {
        const QString intro = touch(QStringLiteral("new/intro.mp4"));
        touch(QStringLiteral("new/logo.png"));
        const QList<Input> inputs{fileInput(1, InputKind::Video, gone(QStringLiteral("old/a/intro.mp4"))),
                                  fileInput(2, InputKind::Image, gone(QStringLiteral("old/a/logo.png"))),
                                  fileInput(3, InputKind::Image, gone(QStringLiteral("old/b/logo.png")))};

        const QList<Relocation> plan = MediaRelocation::plan(inputs, {gone(QStringLiteral("old/a/intro.mp4")), intro});
        QCOMPARE(plan.size(), 2);
        QCOMPARE(plan.at(1).from, gone(QStringLiteral("old/a/logo.png")));
    }

    // Domingo/abertura.mp4 achado; Quarta/abertura.mp4 não veio junto e continua faltando.
    void planDoesNotSwapRepeatedNamesFromDifferentFolders()
    {
        const QString sunday = touch(QStringLiteral("new/Domingo/abertura.mp4"));
        const QList<Input> inputs{fileInput(1, InputKind::Video, gone(QStringLiteral("old/Domingo/abertura.mp4"))),
                                  listInput(2, {gone(QStringLiteral("old/Quarta/abertura.mp4"))})};

        const QList<Relocation> plan =
            MediaRelocation::plan(inputs, {gone(QStringLiteral("old/Domingo/abertura.mp4")), sunday});
        QCOMPARE(plan.size(), 1);
    }

    void planKeepsTheFolderStructureBelowTheMovedRoot()
    {
        // Culto/midias/videos/a.mp4 e Culto/midias/imagens/b.png: a pasta Culto mudou de disco.
        const QString video = touch(QStringLiteral("Novo/Culto/midias/videos/a.mp4"));
        const QString image = touch(QStringLiteral("Novo/Culto/midias/imagens/b.png"));
        const QList<Input> inputs{fileInput(1, InputKind::Video, gone(QStringLiteral("Velho/Culto/midias/videos/a.mp4"))),
                                  listInput(2, {gone(QStringLiteral("Velho/Culto/midias/imagens/b.png"))})};

        const QList<Relocation> plan =
            MediaRelocation::plan(inputs, {gone(QStringLiteral("Velho/Culto/midias/videos/a.mp4")), video});
        QCOMPARE(plan.size(), 2);
        QCOMPARE(plan.at(1).to, image);
    }

    void planIgnoresFilesThatStillExist()
    {
        const QString present = touch(QStringLiteral("Antes/logo.png"));
        touch(QStringLiteral("Depois/logo.png"));
        const QString video = touch(QStringLiteral("Depois/a.mp4"));
        const QList<Input> inputs{fileInput(1, InputKind::Video, gone(QStringLiteral("Antes/a.mp4"))),
                                  fileInput(2, InputKind::Image, present)};
        QCOMPARE(MediaRelocation::plan(inputs, {gone(QStringLiteral("Antes/a.mp4")), video}).size(), 1);
    }

    void relativePathsOnlyInsideTheFolder()
    {
        // A raiz do sistema: "/" no macOS e no Linux, a unidade atual ("D:/") no Windows.
        const QString root = QDir::cleanPath(QFileInfo(QStringLiteral("/")).absoluteFilePath());
        const auto at = [&root](const QString &path) { return root + path; };
        QCOMPARE(MediaPaths::relativeTo(at(QStringLiteral("p/Culto - mídias/a.mp4")), at(QStringLiteral("p"))),
                 QStringLiteral("Culto - mídias/a.mp4"));
        QCOMPARE(MediaPaths::relativeTo(at(QStringLiteral("outra/a.mp4")), at(QStringLiteral("p"))),
                 at(QStringLiteral("outra/a.mp4")));
        QCOMPARE(MediaPaths::relativeTo(at(QStringLiteral("pasta2/a.mp4")), at(QStringLiteral("pasta"))),
                 at(QStringLiteral("pasta2/a.mp4")));
        QCOMPARE(MediaPaths::resolve(QStringLiteral("m/a.mp4"), at(QStringLiteral("p"))), at(QStringLiteral("p/m/a.mp4")));
        QCOMPARE(MediaPaths::resolve(at(QStringLiteral("abs/a.mp4")), at(QStringLiteral("p"))),
                 at(QStringLiteral("abs/a.mp4")));
        QCOMPARE(MediaPaths::resolve(QString(), at(QStringLiteral("p"))), QString());
    }

    void presetStoresInsideMediaRelativeAndReadsItBack()
    {
        const QString inside = touch(QStringLiteral("Presets/Culto - mídias/abertura.mp4"));
        const QString outside = touch(QStringLiteral("Fora/logo.png"));
        Project project;
        project.inputs = {fileInput(1, InputKind::Video, inside), listInput(2, {outside, inside})};
        const QString preset = dir->filePath(QStringLiteral("Presets/Culto.4clip"));
        QString error;
        QVERIFY(PresetFiles::save(preset, project, &error));

        QFile file(preset);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray json = file.readAll();
        QVERIFY(json.contains("\"file\": \"Culto - mídias/abertura.mp4\""));
        QVERIFY(json.contains(outside.toUtf8()));

        Project loaded;
        QVERIFY(PresetFiles::load(preset, &loaded, &error));
        QCOMPARE(loaded.inputs[0].settings.value(QStringLiteral("file")).toString(), inside);
        QCOMPARE(itemFile(loaded.inputs[1], 0), outside);
        QCOMPARE(itemFile(loaded.inputs[1], 1), inside);
    }

    // Só as mídias empacotadas viajam com o .4clip: uma subpasta comum fica absoluta, e copiar
    // só o .4clip para outra pasta não quebra o preset.
    void presetKeepsMediaInAPlainSubfolderAbsolute()
    {
        const QString plain = touch(QStringLiteral("Mesa/Movies/abertura.mp4"));
        const QString otherPack = touch(QStringLiteral("Mesa/Antigo - mídias/logo.png"));
        Project project;
        project.inputs = {fileInput(1, InputKind::Video, plain), fileInput(2, InputKind::Image, otherPack)};
        const QString preset = dir->filePath(QStringLiteral("Mesa/Culto.4clip"));
        QString error;
        QVERIFY(PresetFiles::save(preset, project, &error));

        QFile file(preset);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray json = file.readAll();
        QVERIFY(json.contains(QByteArrayLiteral("\"file\": \"") + plain.toUtf8() + '"'));
        QVERIFY(json.contains("\"file\": \"Antigo - mídias/logo.png\""));
    }

    void movedPresetFolderStillFindsRelativeMedia()
    {
        const QString inside = touch(QStringLiteral("A/Culto - mídias/abertura.mp4"));
        Project project;
        project.inputs = {fileInput(1, InputKind::Video, inside)};
        QString error;
        QVERIFY(PresetFiles::save(dir->filePath(QStringLiteral("A/Culto.4clip")), project, &error));
        QVERIFY(QDir().rename(dir->filePath(QStringLiteral("A")), dir->filePath(QStringLiteral("Pendrive"))));

        Project loaded;
        QVERIFY(PresetFiles::load(dir->filePath(QStringLiteral("Pendrive/Culto.4clip")), &loaded, &error));
        QCOMPARE(loaded.inputs[0].settings.value(QStringLiteral("file")).toString(),
                 dir->filePath(QStringLiteral("Pendrive/Culto - mídias/abertura.mp4")));
        QVERIFY(MissingMedia::find(loaded).isEmpty());
    }

    void oldAbsolutePresetStillOpens()
    {
        const QString video = touch(QStringLiteral("midias/a.mp4"));
        const QByteArray json = QStringLiteral(R"({"fourclip": 1, "name": "Antigo", "inputs": [
            {"id": 1, "name": "Vídeo", "kind": "Video", "settings": {"file": "%1"}}]})")
                                    .arg(video)
                                    .toUtf8();
        const QString preset = dir->filePath(QStringLiteral("outra/antigo.4clip"));
        QDir().mkpath(QFileInfo(preset).absolutePath());
        QFile file(preset);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(json);
        file.close();

        Project loaded;
        QString error;
        QVERIFY(PresetFiles::load(preset, &loaded, &error));
        QCOMPARE(loaded.inputs[0].settings.value(QStringLiteral("file")).toString(), video);
    }

    void relocateRewritesTheFourclipKeepingUnknownInputs()
    {
        const QString preset = dir->filePath(QStringLiteral("p/Culto.4clip"));
        const QString video = touch(QStringLiteral("p/Culto - mídias/a.mp4"));
        const QByteArray json = QByteArrayLiteral(R"({"fourclip": 1, "name": "Culto", "futuro": 7, "inputs": [
            {"id": 1, "name": "Vídeo", "kind": "Video", "detail": "Vídeo · antigo.mp4", "settings": {"file": "/sumiu/antigo.mp4", "loop": true}},
            {"id": 2, "name": "Lista", "kind": "List", "settings": {"items": [{"file": "/sumiu/a.mp4", "seconds": 4}]}},
            {"id": 3, "name": "Hinário", "kind": "PluginDeOutroLugar", "settings": {"plugin": "x"}}]})");
        QDir().mkpath(QFileInfo(preset).absolutePath());
        QFile file(preset);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(json);
        file.close();

        QString error;
        QVERIFY(PresetFiles::relocate(preset, {{QStringLiteral("/sumiu/a.mp4"), video},
                                               {QStringLiteral("/sumiu/antigo.mp4"), video}}, &error));

        QVERIFY(file.open(QIODevice::ReadOnly));
        const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
        QCOMPARE(root.value(QStringLiteral("fourclip")).toInt(), 1);
        QCOMPARE(root.value(QStringLiteral("futuro")).toInt(), 7);
        const QJsonArray inputs = root.value(QStringLiteral("inputs")).toArray();
        QCOMPARE(inputs.size(), 3);
        const QJsonObject videoSettings = inputs.at(0).toObject().value(QStringLiteral("settings")).toObject();
        QCOMPARE(videoSettings.value(QStringLiteral("file")).toString(), QStringLiteral("Culto - mídias/a.mp4"));
        QCOMPARE(videoSettings.value(QStringLiteral("loop")).toBool(), true);
        QCOMPARE(inputs.at(0).toObject().value(QStringLiteral("detail")).toString(), QStringLiteral("Vídeo · a.mp4"));
        QVERIFY(!inputs.at(1).toObject().contains(QStringLiteral("detail")));
        const QJsonObject item = inputs.at(1).toObject().value(QStringLiteral("settings")).toObject()
                                     .value(QStringLiteral("items")).toArray().at(0).toObject();
        QCOMPARE(item.value(QStringLiteral("file")).toString(), QStringLiteral("Culto - mídias/a.mp4"));
        QCOMPARE(item.value(QStringLiteral("seconds")).toInt(), 4);
        QCOMPARE(inputs.at(2).toObject().value(QStringLiteral("kind")).toString(), QStringLiteral("PluginDeOutroLugar"));
    }

    void relocateRefusesSomethingThatIsNotAPreset()
    {
        const QString notPreset = touch(QStringLiteral("x.4clip"), QByteArrayLiteral("{}"));
        QString error;
        QVERIFY(!PresetFiles::relocate(notPreset, {{QStringLiteral("/a"), QStringLiteral("/b")}}, &error));
        QVERIFY(!error.isEmpty());
        QFile file(notPreset);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArrayLiteral("{}"));
    }
};

QTEST_GUILESS_MAIN(TestMediaRelocation)
#include "tst_mediarelocation.moc"
