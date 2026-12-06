#include "CameraCatalog.h"
#include "DeviceLabels.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "InputsController.h"
#include "OverlayController.h"
#include "ProjectSerializer.h"
#include "SwitcherController.h"
#include "TransitionsController.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

// Duas placas HDMI→USB do mesmo modelo no Windows: o mesmo nome e ids do win-dshow
// ("nome:caminho do aparelho", com '#' gravado como "#22") diferentes só pelo caminho.
const QString UsbVideo = QStringLiteral("USB Video");
const QString CardA = QStringLiteral(
    "USB Video:\\\\?\\usb#22vid_534d&pid_2109&mi_00#226&2c1e0a5&0&0000#22{65e8773d-8f56-11d0-a3b9-00a0c9223196}\\global");
const QString CardB = QStringLiteral(
    "USB Video:\\\\?\\usb#22vid_534d&pid_2109&mi_00#226&3a9f71b&0&0000#22{65e8773d-8f56-11d0-a3b9-00a0c9223196}\\global");

QString idAt(const QVariantList &devices, int row)
{
    return devices.at(row).toMap().value(QStringLiteral("id")).toString();
}

QString nameAt(const QVariantList &devices, int row)
{
    return devices.at(row).toMap().value(QStringLiteral("name")).toString();
}

QVariantMap cameraDraft(const QString &device, const QString &label)
{
    return {
        {QStringLiteral("kind"), int(InputKind::Camera)},
        {QStringLiteral("name"), QStringLiteral("Câmera")},
        {QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), device}}},
        {QStringLiteral("sourceLabel"), label},
    };
}

} // namespace

class TestCameraCatalog : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;

    CameraCatalog *catalog() const { return library->cameras(); }

    // A leitura do motor chega pela fila do Qt, como a do ObsEngine.
    void scan(const QList<DeviceInfo> &cameras)
    {
        engine->fakeCameras = cameras;
        const int before = engine->deviceQueries;
        catalog()->refresh();
        QTRY_COMPARE(engine->deviceQueries, before + 1);
    }

    void scanTwoEqualCards() { scan({{CardA, UsbVideo}, {CardB, UsbVideo}}); }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
    }

    void cleanup()
    {
        delete library;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    // --- DeviceLabels ---

    void labelsKeepUniqueNames()
    {
        const QStringList names{QStringLiteral("Câmera FaceTime HD"), UsbVideo};
        QCOMPARE(DeviceLabels::distinct(names), names);
        QVERIFY(DeviceLabels::distinct({}).isEmpty());
    }

    void labelsNumberRepeatedNamesFromTheSecond()
    {
        const QStringList names{UsbVideo, QStringLiteral("Iriun"), UsbVideo, UsbVideo};
        const QStringList expected{UsbVideo, QStringLiteral("Iriun"), QStringLiteral("USB Video (2)"),
                                   QStringLiteral("USB Video (3)")};
        QCOMPARE(DeviceLabels::distinct(names), expected);
    }

    // O número nunca repete um nome que já está na lista.
    void labelsSkipNamesAlreadyInTheList()
    {
        const QStringList names{UsbVideo, QStringLiteral("USB Video (2)"), UsbVideo};
        const QStringList expected{UsbVideo, QStringLiteral("USB Video (2)"), QStringLiteral("USB Video (3)")};
        QCOMPARE(DeviceLabels::distinct(names), expected);
    }

    void labelsKeepPlaceholdersOfTheDeviceName()
    {
        const QStringList names{QStringLiteral("Cam %2"), QStringLiteral("Cam %2")};
        QCOMPARE(DeviceLabels::distinct(names), (QStringList{QStringLiteral("Cam %2"), QStringLiteral("Cam %2 (2)")}));
    }

    // --- CameraCatalog ---

    // Ler a lista nunca enumera: antes da primeira leitura ela está vazia e "não lida".
    void listWaitsForTheFirstScan()
    {
        QVERIFY(!catalog()->scanned());
        QVERIFY(catalog()->devices().isEmpty());
        QCOMPARE(engine->deviceQueries, 0);

        catalog()->refresh();
        QCOMPARE(engine->cameraScans, 1);
        QVERIFY(!catalog()->scanned()); // a leitura chega depois de refresh voltar
        QTRY_VERIFY(catalog()->scanned());
        QCOMPARE(catalog()->devices().size(), 1);
    }

    // O bug do notebook da igreja: as duas placas iguais aparecem, cada uma com o próprio id, e o
    // nome mostrado diferencia as duas.
    void twoEqualCardsAreBothListedWithDistinctNames()
    {
        scanTwoEqualCards();
        const QVariantList devices = catalog()->devices();
        QCOMPARE(devices.size(), 2);
        QCOMPARE(idAt(devices, 0), CardA);
        QCOMPARE(idAt(devices, 1), CardB);
        QCOMPARE(nameAt(devices, 0), UsbVideo);
        QCOMPARE(nameAt(devices, 1), QStringLiteral("USB Video (2)"));
    }

    void sameCamerasAgainDoNotNotify()
    {
        QSignalSpy changed(catalog(), &CameraCatalog::changed);
        scanTwoEqualCards();
        QCOMPARE(changed.count(), 1);
        scanTwoEqualCards();
        QCOMPARE(changed.count(), 1);
    }

    // Placa ligada com o 4clip aberto: a próxima leitura (o diálogo pede ao abrir) a mostra.
    // Antes, a lista era lida uma vez pelo formulário e ficava velha até trocar de tipo.
    void cardPluggedLaterAppearsOnRefresh()
    {
        QSignalSpy changed(catalog(), &CameraCatalog::changed);
        scan({{CardA, UsbVideo}});
        QCOMPARE(catalog()->devices().size(), 1);
        scanTwoEqualCards();
        QCOMPARE(changed.count(), 2);
        QCOMPARE(idAt(catalog()->devices(), 1), CardB);
    }

    // Sem câmera nenhuma, a leitura chegou: agora a lista vazia quer dizer "nenhuma câmera".
    void emptyScanStillMarksScanned()
    {
        QSignalSpy changed(catalog(), &CameraCatalog::changed);
        scan({});
        QVERIFY(catalog()->scanned());
        QCOMPARE(changed.count(), 1);
    }

    void firstFreeSkipsCamerasInUse()
    {
        scanTwoEqualCards();
        QCOMPARE(catalog()->firstFree({}), CardA);
        QCOMPARE(catalog()->firstFree({CardA}), CardB);
        QCOMPARE(catalog()->firstFree({CardA, CardB}), CardA); // todas ocupadas: a primeira
        QCOMPARE(catalog()->firstFree({QStringLiteral("default")}), CardB); // padrão = a primeira
    }

    void firstFreeWithoutCamerasIsEmpty()
    {
        QVERIFY(catalog()->firstFree({}).isEmpty());
        scan({});
        QVERIFY(catalog()->firstFree({CardA}).isEmpty());
    }

    void retranslateNotifiesOnlyWithCameras()
    {
        QSignalSpy changed(catalog(), &CameraCatalog::changed);
        catalog()->retranslate();
        QCOMPARE(changed.count(), 0);
        scanTwoEqualCards();
        library->retranslate();
        QCOMPARE(changed.count(), 2);
    }

    // --- InputsController ---

    // O diálogo abria sempre na primeira da lista, a placa que já era a Câmera 1: agora abre na livre.
    void freeCameraSkipsTheCardAlreadyInAnInput()
    {
        scanTwoEqualCards();
        QCOMPARE(library->freeCamera(), CardA);
        QVERIFY(library->add(cameraDraft(CardA, UsbVideo)) != NoInput);
        QCOMPARE(library->freeCamera(), CardB);
    }

    // Abrir o "Adicionar input" lê a lista guardada: o motor não enumera de novo.
    void devicesListBothCardsWithoutEnumerating()
    {
        scanTwoEqualCards();
        const int queries = engine->deviceQueries;
        const QVariantList devices = library->devices(int(InputKind::Camera));
        library->devices(int(InputKind::Camera));
        QCOMPARE(engine->deviceQueries, queries);
        QCOMPARE(devices.size(), 2);
        QCOMPARE(nameAt(devices, 1), QStringLiteral("USB Video (2)"));
    }

    // O preset grava o id que diferencia as placas (o nome numerado só vai no detalhe do cartão),
    // e o id lido de volta (o mesmo formato das versões anteriores) ainda aponta a mesma placa.
    void presetKeepsTheIdThatTellsTheCardsApart()
    {
        scanTwoEqualCards();
        const int id = library->add(cameraDraft(CardB, QStringLiteral("USB Video (2)")));
        QCOMPARE(inputs->find(id)->settings.value(QStringLiteral("device")).toString(), CardB);
        QCOMPARE(inputs->find(id)->detail, QStringLiteral("Câmera · USB Video (2)"));

        Project project;
        project.name = QStringLiteral("Culto");
        project.inputs = inputs->inputs();
        Project back;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(ProjectSerializer::toJson(project), &back, &error), qPrintable(error));
        QCOMPARE(back.inputs.size(), 1);
        QCOMPARE(back.inputs.constFirst().settings.value(QStringLiteral("device")).toString(), CardB);

        inputs->setInputs(back.inputs);
        QCOMPARE(library->freeCamera(), CardA); // a placa B do preset continua reconhecida
    }
};

QTEST_GUILESS_MAIN(TestCameraCatalog)
#include "tst_cameracatalog.moc"
