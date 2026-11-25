#include "FakeEngine.h"
#include "NdiDiscoveryController.h"
#include "NdiSourceModel.h"
#include "NdiSourceName.h"
#include "SimulatedEngine.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Fontes NDI da aba NDI do "Adicionar input": procurar só com a tela aberta, uma vez só; sem
// runtime, nada; a lista muda por diferença (sem reset) e marca a saída deste 4clip.
class TestNdiDiscoveryController : public QObject
{
    Q_OBJECT

private:
    static const QString Here() { return QStringLiteral("ESTUDIO"); }

    FakeEngine *engine = nullptr;
    NdiDiscoveryController *discovery = nullptr;

    static NdiSourceInfo source(const QString &name, const QString &address = {})
    {
        return {name, address};
    }

    NdiSourceModel *model() const { return discovery->sources(); }

    QString nameAt(int row) const
    {
        return model()->data(model()->index(row), NdiSourceModel::NameRole).toString();
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        discovery = new NdiDiscoveryController(engine, Here(), this);
    }

    void cleanup()
    {
        delete discovery;
        delete engine;
    }

    void watchersTurnDiscoveryOnAndOffOnce()
    {
        QSignalSpy changed(discovery, &NdiDiscoveryController::activeChanged);
        discovery->watch();
        discovery->watch(); // a lista aparece duas vezes na tela: uma procura só
        QVERIFY(discovery->active());
        discovery->unwatch();
        discovery->unwatch();
        discovery->unwatch(); // a mais: ignorado

        QCOMPARE(engine->ndiDiscoveryCalls, (QList<bool>{true, false}));
        QCOMPARE(changed.size(), 2);
        QCOMPARE(discovery->watchers(), 0);
    }

    // O painel de propriedades aberto e o "Adicionar input" que fecha: o painel continua com a
    // procura e a lista (antes, fechar o diálogo esvaziava a lista do painel).
    void releasingOneWatcherKeepsTheOther()
    {
        discovery->watch(); // painel de propriedades
        discovery->watch(); // Adicionar input › NDI
        emit engine->ndiSourcesChanged({source(QStringLiteral("SALA-2 (Câmera 1)"))});

        discovery->unwatch(); // o diálogo fechou

        QVERIFY(discovery->active());
        QCOMPARE(model()->count(), 1);
        QCOMPARE(engine->ndiDiscoveryCalls, QList<bool>{true});
        discovery->unwatch();
        QVERIFY(!discovery->active());
        QCOMPARE(model()->count(), 0);
    }

    // Lista vazia logo depois de ligar não é "nenhuma fonte": o NDI ainda está ouvindo a rede.
    void searchedOnlyAfterTheNetworkHadTimeToAnswer()
    {
        QSignalSpy searched(discovery, &NdiDiscoveryController::searchedChanged);
        discovery->watch();
        emit engine->ndiSourcesChanged({});
        QVERIFY(!discovery->searched());

        QTRY_VERIFY_WITH_TIMEOUT(discovery->searched(), NdiDiscoveryController::SettleMs * 2);
        discovery->searchAgain();
        QVERIFY(!discovery->searched());
        QTRY_VERIFY_WITH_TIMEOUT(discovery->searched(), NdiDiscoveryController::SettleMs * 2);
        discovery->unwatch();
        QVERIFY(!discovery->searched());
        QCOMPARE(searched.size(), 4);
    }

    void withoutRuntimeNothingIsAskedOfTheEngine_data()
    {
        QTest::addColumn<int>("state");
        QTest::newRow("sem runtime") << int(RuntimeState::Missing);
        QTest::newRow("versão antiga") << int(RuntimeState::Incomplete);
        QTest::newRow("motor sem NDI") << int(RuntimeState::NotInThisEngine);
    }

    void withoutRuntimeNothingIsAskedOfTheEngine()
    {
        QFETCH(int, state);
        engine->ndi = RuntimeState(state);
        QSignalSpy changed(discovery, &NdiDiscoveryController::activeChanged);

        discovery->watch();
        discovery->searchAgain();
        discovery->unwatch();

        QVERIFY(!discovery->active());
        QVERIFY(engine->ndiDiscoveryCalls.isEmpty());
        QCOMPARE(changed.size(), 0);
    }

    void searchAgainRestartsAndEmptiesTheList()
    {
        discovery->watch();
        emit engine->ndiSourcesChanged({source(QStringLiteral("SALA-2 (Câmera 1)"))});
        QCOMPARE(model()->count(), 1);

        discovery->searchAgain();

        QCOMPARE(engine->ndiDiscoveryCalls, (QList<bool>{true, false, true}));
        QCOMPARE(model()->count(), 0);
        QVERIFY(discovery->active());
    }

    void searchAgainWhileOffDoesNothing()
    {
        discovery->searchAgain();
        QVERIFY(engine->ndiDiscoveryCalls.isEmpty());
    }

    void listOnlyCountsWhileActive()
    {
        emit engine->ndiSourcesChanged({source(QStringLiteral("SALA-2 (Câmera 1)"))});
        QCOMPARE(model()->count(), 0); // ninguém procurou: resposta atrasada não entra

        discovery->watch();
        emit engine->ndiSourcesChanged({source(QStringLiteral("SALA-2 (Câmera 1)"))});
        QCOMPARE(model()->count(), 1);

        discovery->unwatch();
        QCOMPARE(model()->count(), 0);
    }

    void modelAppliesDifferencesWithoutReset()
    {
        QAbstractItemModelTester tester(model(), QAbstractItemModelTester::FailureReportingMode::QtTest);
        QSignalSpy reset(model(), &QAbstractItemModel::modelReset);
        QSignalSpy inserted(model(), &QAbstractItemModel::rowsInserted);
        QSignalSpy removed(model(), &QAbstractItemModel::rowsRemoved);
        QSignalSpy changed(model(), &QAbstractItemModel::dataChanged);
        QSignalSpy counted(model(), &NdiSourceModel::countChanged);
        discovery->watch();

        const QString pulpit = QStringLiteral("PULPITO-CAM (Câmera 1)");
        const QString lyrics = QStringLiteral("NOTEBOOK-MIDIA (Letras)");
        const QString back = QStringLiteral("GERAL-CAM (Câmera 2)");
        emit engine->ndiSourcesChanged({source(pulpit, QStringLiteral("192.168.0.21:5961")), source(lyrics)});
        QCOMPARE(inserted.size(), 2);

        // A letra sumiu, o púlpito mudou de endereço e a câmera do fundo apareceu.
        emit engine->ndiSourcesChanged({source(back), source(pulpit, QStringLiteral("192.168.0.30:5961"))});

        QCOMPARE(reset.size(), 0);
        QCOMPARE(removed.size(), 1);
        QCOMPARE(inserted.size(), 3);
        QCOMPARE(changed.size(), 1);
        QCOMPARE(changed.first().at(2).value<QList<int>>(), QList<int>{NdiSourceModel::AddressRole});
        QCOMPARE(model()->count(), 2);
        QCOMPARE(nameAt(0), pulpit); // quem ficou não muda de lugar
        QCOMPARE(nameAt(1), back);
        QCOMPARE(model()->data(model()->index(0), NdiSourceModel::AddressRole).toString(),
                 QStringLiteral("192.168.0.30:5961"));
        QCOMPARE(counted.size(), 1); // 0 -> 2; depois 2 -> 1 -> 2 termina igual e não avisa de novo
    }

    void sameListChangesNothing()
    {
        discovery->watch();
        const NdiSourceList list{source(QStringLiteral("SALA-2 (Câmera 1)"), QStringLiteral("10.0.0.2:5961"))};
        emit engine->ndiSourcesChanged(list);
        QSignalSpy changed(model(), &QAbstractItemModel::dataChanged);
        QSignalSpy inserted(model(), &QAbstractItemModel::rowsInserted);

        emit engine->ndiSourcesChanged(list);

        QCOMPARE(changed.size(), 0);
        QCOMPARE(inserted.size(), 0);
    }

    void repeatedNamesCountOnce()
    {
        discovery->watch();
        const QString name = QStringLiteral("SALA-2 (Câmera 1)");
        emit engine->ndiSourcesChanged({source(name), source(name)});
        QCOMPARE(model()->count(), 1);
        QVERIFY(model()->contains(name));
        QVERIFY(!model()->contains(QStringLiteral("SALA-2")));
    }

    void rolesSplitMachineAndSourceAndMarkOwnOutput()
    {
        discovery->watch();
        emit engine->ndiSourcesChanged({source(QStringLiteral("estudio (4clip 3)")),
                                        source(QStringLiteral("SALA-2 (4clip 1)")),
                                        source(QStringLiteral("ESTUDIO (Letras)"))});

        const auto role = [this](int row, int dataRole) { return model()->data(model()->index(row), dataRole); };
        QCOMPARE(role(0, NdiSourceModel::MachineRole).toString(), QStringLiteral("estudio"));
        QCOMPARE(role(0, NdiSourceModel::SourceNameRole).toString(), QStringLiteral("4clip 3"));
        QVERIFY(role(0, NdiSourceModel::OwnOutputRole).toBool());  // saída deste 4clip
        QVERIFY(!role(1, NdiSourceModel::OwnOutputRole).toBool()); // 4clip de outro computador
        QVERIFY(!role(2, NdiSourceModel::OwnOutputRole).toBool()); // outro programa aqui
    }

    void sourceNameParts_data()
    {
        QTest::addColumn<QString>("name");
        QTest::addColumn<QString>("machine");
        QTest::addColumn<QString>("source");
        QTest::newRow("comum") << "PULPITO-CAM (Câmera 1)" << "PULPITO-CAM" << "Câmera 1";
        QTest::newRow("parênteses dentro") << "MIDIA (Letras (telão))" << "MIDIA" << "Letras (telão)";
        QTest::newRow("sem parênteses") << "CAMERA-SOLTA" << "CAMERA-SOLTA" << "";
        QTest::newRow("vazio") << "" << "" << "";
    }

    void sourceNameParts()
    {
        QFETCH(QString, name);
        QFETCH(QString, machine);
        QFETCH(QString, source);
        QCOMPARE(NdiSourceName::machine(name), machine);
        QCOMPARE(NdiSourceName::source(name), source);
    }

    void fourclipOutputNeedsThisMachineAndTheFourclipSender()
    {
        QVERIFY(NdiSourceName::isFourclipOutput(QStringLiteral("ESTUDIO (4clip 12)"), Here()));
        // Como o NDI 6 do macOS anuncia (conferido com o NDI Tools 6.4).
        QVERIFY(NdiSourceName::isFourclipOutput(QStringLiteral("ESTUDIO.LOCAL (4clip 4)"), Here()));
        QVERIFY(!NdiSourceName::isFourclipOutput(QStringLiteral("ESTUDIO2.LOCAL (4clip 4)"), Here()));
        QVERIFY(!NdiSourceName::isFourclipOutput(QStringLiteral("ESTUDIO (4clip)"), Here()));
        QVERIFY(!NdiSourceName::isFourclipOutput(QStringLiteral("ESTUDIO (4clip 1 extra)"), Here()));
        QVERIFY(!NdiSourceName::isFourclipOutput(QStringLiteral("ESTUDIO (4clip 1)"), QString()));
    }

    void destroyingWhileActiveTurnsDiscoveryOff()
    {
        discovery->watch();
        delete discovery;
        discovery = nullptr;
        QCOMPARE(engine->ndiDiscoveryCalls, (QList<bool>{true, false}));
    }

    // O simulado sem o NDI (capturas com FOURCLIP_SIMULATED_NDI) não oferece a saída nem procura.
    void simulatedEngineWithoutNdiNeitherSendsNorSearches()
    {
        SimulatedEngine simulated;
        QVERIFY(simulated.supportsEngineOutput(EngineOutputKind::Ndi));
        simulated.setNdiRuntime(RuntimeState::Missing);
        QVERIFY(!simulated.supportsEngineOutput(EngineOutputKind::Ndi));
        QVERIFY(simulated.supportsEngineOutput(EngineOutputKind::VirtualCamera));

        QSignalSpy found(&simulated, &Engine::ndiSourcesChanged);
        simulated.setNdiDiscovery(true);
        QTest::qWait(50);
        QVERIFY(found.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestNdiDiscoveryController)
#include "tst_ndidiscoverycontroller.moc"
