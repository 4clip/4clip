#include "ApiState.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "InputSignalWatch.h"
#include "InputSignalWebhookEvents.h"
#include "InputsController.h"
#include "ListenerPortProbe.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "RecordingController.h"
#include "SimulatedEngine.h"
#include "StreamSource.h"
#include "StreamUrl.h"
#include "StreamingController.h"
#include "SwitcherController.h"
#include "TransitionsController.h"
#include "WebhookEvents.h"

#include <QJsonArray>
#include <QSignalSpy>
#include <QTest>
#include <QUdpSocket>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

constexpr int RecoverTimeoutMs = ListenerPortProbe::RetryMs * 3;

// Outro programa escutando numa porta UDP (como o OBS Studio ou outro 4clip com um SRT listener).
std::unique_ptr<QUdpSocket> occupyPort()
{
    auto socket = std::make_unique<QUdpSocket>();
    if (!socket->bind(QHostAddress::AnyIPv4, 0, QAbstractSocket::DontShareAddress))
        return nullptr;
    return socket;
}

// Endereço reservado para documentação (TEST-NET-1): nunca é de uma rede deste computador.
const QString MissingAddress = QStringLiteral("192.0.2.1");

Input listenerOn(InputId id, int port, const QString &host = {})
{
    StreamSource source = StreamSource::listenerDefault();
    source.url = host.isEmpty() ? StreamUrl::listenerUrl(port) : QStringLiteral("srt://%1:%2").arg(host).arg(port);
    Input input;
    input.id = id;
    input.name = QStringLiteral("Celular");
    input.kind = InputKind::Stream;
    input.settings = source.toSettings();
    return input;
}

} // namespace

// Input Stream que escuta numa porta já ocupada por outro programa: o estado PortInUse chega ao
// modelo, vira "failed" com o motivo na API, input.signal_failed nos webhooks (uma vez por
// entrada, sem "voltou" depois) e o motor simulado tenta de novo até a porta ficar livre.
class TestPortInUse : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;
    InputSignalWatch *watch = nullptr;

    int addListener(const QString &host = {})
    {
        const Input input = listenerOn(inputs->nextId(), StreamSource::DefaultListenerPort, host);
        inputs->append(input);
        return input.id;
    }

    void signal(int id, InputSignal::Value value) { emit engine->inputSignalChanged(id, int(value)); }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        transitions = new TransitionsController(this);
        switcher = new SwitcherController(engine, inputs, transitions, this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
        watch = new InputSignalWatch(engine, inputs, {}, this);
    }

    void cleanup()
    {
        for (QObject *each : std::initializer_list<QObject *>{watch, library, overlays, switcher, transitions, inputs, engine})
            delete each;
    }

    void keysAndReasons()
    {
        QCOMPARE(InputSignal::key(InputSignal::PortInUse), QStringLiteral("failed"));
        QCOMPARE(InputSignal::reason(InputSignal::PortInUse), QStringLiteral("port_in_use"));
        QCOMPARE(InputSignal::key(InputSignal::AddressMissing), QStringLiteral("failed"));
        QCOMPARE(InputSignal::reason(InputSignal::AddressMissing), QStringLiteral("address_missing"));
        for (const InputSignal::Value other : {InputSignal::None, InputSignal::Connecting, InputSignal::Live, InputSignal::Lost})
            QVERIFY(InputSignal::reason(other).isEmpty());
    }

    void failedOncePerEntryAndNeverRestored()
    {
        const int id = addListener();
        QSignalSpy failed(watch, &InputSignalWatch::signalFailed);
        QSignalSpy lost(watch, &InputSignalWatch::signalLost);
        QSignalSpy restored(watch, &InputSignalWatch::signalRestored);

        signal(id, InputSignal::Connecting);
        signal(id, InputSignal::PortInUse);
        signal(id, InputSignal::PortInUse); // igual: sem aviso
        QCOMPARE(inputs->signalOf(id), int(InputSignal::PortInUse));
        QCOMPARE(failed.size(), 1);
        QCOMPARE(failed.first().at(1).toInt(), int(InputSignal::PortInUse));

        signal(id, InputSignal::Connecting); // "Reconectar" com a porta ainda tomada: a mesma falha
        signal(id, InputSignal::PortInUse);
        QCOMPARE(failed.size(), 1);

        signal(id, InputSignal::Connecting); // a porta soltou
        signal(id, InputSignal::Live);
        QCOMPARE(restored.size(), 0); // nunca tinha chegado: não é "voltou"
        QCOMPARE(lost.size(), 0);

        signal(id, InputSignal::Connecting); // depois de receber, a porta tomada de novo: falha nova
        signal(id, InputSignal::PortInUse);
        QCOMPARE(failed.size(), 2);
    }

    void missingAddressFailsOncePerEntry()
    {
        const int id = addListener(MissingAddress);
        QSignalSpy failed(watch, &InputSignalWatch::signalFailed);
        signal(id, InputSignal::Connecting);
        signal(id, InputSignal::AddressMissing);
        signal(id, InputSignal::Connecting); // "Reconectar" com a rede ainda ausente: a mesma falha
        signal(id, InputSignal::AddressMissing);
        QCOMPARE(failed.size(), 1);
        QCOMPARE(failed.first().at(1).toInt(), int(InputSignal::AddressMissing));
    }

    void webhookSaysWhichAddress()
    {
        const int id = addListener(MissingAddress);
        InputSignalWebhookEvents events(watch, inputs);
        QSignalSpy occurred(&events, &InputSignalWebhookEvents::occurred);
        signal(id, InputSignal::AddressMissing);
        QCOMPARE(occurred.size(), 1);
        const QJsonObject data = occurred.first().at(1).toJsonObject();
        QCOMPARE(data.value(QStringLiteral("reason")).toString(), QStringLiteral("address_missing"));
        QCOMPARE(data.value(QStringLiteral("address")).toString(), MissingAddress);
        QCOMPARE(data.value(QStringLiteral("port")).toInt(), StreamSource::DefaultListenerPort);

        const int everywhere = addListener(); // todas as interfaces: sem "address" (direto no modelo)
        signal(everywhere, InputSignal::PortInUse);
        QCOMPARE(occurred.size(), 2);
        QVERIFY(!occurred.last().at(1).toJsonObject().contains(QStringLiteral("address")));
    }

    void webhookSaysWhyAndWhichPort()
    {
        const int id = addListener();
        InputSignalWebhookEvents events(watch, inputs);
        QSignalSpy occurred(&events, &InputSignalWebhookEvents::occurred);
        signal(id, InputSignal::PortInUse);

        QCOMPARE(occurred.size(), 1);
        QCOMPARE(occurred.first().at(0).toString(), QStringLiteral("input.signal_failed"));
        const QJsonObject data = occurred.first().at(1).toJsonObject();
        QCOMPARE(data.value(QStringLiteral("reason")).toString(), QStringLiteral("port_in_use"));
        QCOMPARE(data.value(QStringLiteral("port")).toInt(), StreamSource::DefaultListenerPort);
        QCOMPARE(data.value(QStringLiteral("input")).toObject().value(QStringLiteral("id")).toInt(), id);
        QVERIFY(WebhookEvents::isKnown(QStringLiteral("input.signal_failed")));
    }

    void apiStateHasSignalAndReason()
    {
        MemorySecretStore store;
        StreamingController streaming(&store, keepChosenMix);
        RecordingController recording([] { return QStringLiteral("Evento"); }, {}, keepChosenMix);
        OutputController output(engine, &streaming, &recording);
        MediaController media(engine, inputs);
        ApiState state({inputs, switcher, overlays, &output, &media});
        const int id = addListener();
        const auto inputJson = [&state] {
            return state.state().value(QStringLiteral("inputs")).toArray().first().toObject();
        };

        signal(id, InputSignal::PortInUse);
        QCOMPARE(inputJson().value(QStringLiteral("signal")).toString(), QStringLiteral("failed"));
        QCOMPARE(inputJson().value(QStringLiteral("reason")).toString(), QStringLiteral("port_in_use"));

        signal(id, InputSignal::Connecting);
        QCOMPARE(inputJson().value(QStringLiteral("signal")).toString(), QStringLiteral("connecting"));
        QVERIFY(!inputJson().contains(QStringLiteral("reason")));
    }

    void probeSeesAnotherProgram()
    {
        auto other = occupyPort();
        QVERIFY(other);
        const int port = other->localPort();
        QVERIFY(ListenerPortProbe::inUse(port));
        other.reset();
        QVERIFY(!ListenerPortProbe::inUse(port));
        QVERIFY(!ListenerPortProbe::inUse(0));
    }

    void probeSeesAMissingAddress()
    {
        auto free = occupyPort(); // só para achar uma porta livre
        QVERIFY(free);
        const int port = free->localPort();
        free.reset();
        QCOMPARE(ListenerPortProbe::check(MissingAddress, port), ListenerPortProbe::State::AddressMissing);
        // Nome: a conferência não consulta DNS, quem decide é o libsrt (nada de "rede ausente").
        QCOMPARE(ListenerPortProbe::check(QStringLiteral("estudio.local"), port), ListenerPortProbe::State::Free);
        QCOMPARE(ListenerPortProbe::check(QStringLiteral("127.0.0.1"), port), ListenerPortProbe::State::Free);
        QCOMPARE(ListenerPortProbe::check({}, port), ListenerPortProbe::State::Free);
    }

    // "localhost" é 127.0.0.1: a porta ocupada ali é vista, não vira "rede ausente".
    void probeTreatsLocalhostAsLoopback()
    {
        QUdpSocket local;
        QVERIFY(local.bind(QHostAddress::LocalHost, 0, QAbstractSocket::DontShareAddress));
        QCOMPARE(ListenerPortProbe::check(QStringLiteral("localhost"), local.localPort()),
                 ListenerPortProbe::State::InUse);
        const int port = local.localPort();
        local.close();
        QCOMPARE(ListenerPortProbe::check(QStringLiteral("LocalHost"), port), ListenerPortProbe::State::Free);
    }

    // Os dois motores traduzem a conferência pela mesma função.
    void probeStateBecomesTheSignal()
    {
        QCOMPARE(ListenerPortProbe::signalOf(ListenerPortProbe::State::Free), InputSignal::None);
        QCOMPARE(ListenerPortProbe::signalOf(ListenerPortProbe::State::InUse), InputSignal::PortInUse);
        QCOMPARE(ListenerPortProbe::signalOf(ListenerPortProbe::State::AddressMissing), InputSignal::AddressMissing);
    }

    // Ocupante no mesmo endereço ou em todas as interfaces: a porta do listener está em uso.
    void probeOnOneAddressSeesHolders()
    {
        QUdpSocket local;
        QVERIFY(local.bind(QHostAddress::LocalHost, 0, QAbstractSocket::DontShareAddress));
        QCOMPARE(ListenerPortProbe::check(QStringLiteral("127.0.0.1"), local.localPort()), ListenerPortProbe::State::InUse);
#ifdef Q_OS_WIN
        QSKIP("No Windows um endereço só pode ser ocupado por cima de quem está em todas as interfaces "
              "(o listener abre do mesmo jeito): a porta fica livre para ele");
#endif
        auto everywhere = occupyPort();
        QVERIFY(everywhere);
        QCOMPARE(ListenerPortProbe::check(QStringLiteral("127.0.0.1"), everywhere->localPort()),
                 ListenerPortProbe::State::InUse);
    }

    // A porta sugerida para um listener novo pula a que outro programa já ocupa (senão o input
    // nasceria "porta em uso").
    void suggestedPortSkipsAnotherProgram()
    {
        const int port = StreamSource::DefaultListenerPort;
        QUdpSocket other; // se não abrir, outro programa já está nela: ocupada do mesmo jeito
        other.bind(QHostAddress::AnyIPv4, quint16(port), QAbstractSocket::DontShareAddress);
        QVERIFY(ListenerPortProbe::inUse(port));
        QVERIFY(library->freeListenerPort(-1) != port);
        QCOMPARE(StreamUrl::freeListenerPort(port, {}, [](int candidate) { return candidate == StreamSource::DefaultListenerPort; }),
                 port + 1);
    }

    // Motor simulado, com o mesmo contrato do ObsEngine: Connecting, PortInUse na conferência
    // seguinte (ainda ocupada) e, liberada, Connecting sem ninguém apertar nada.
    void simulatedEngineWaitsForThePort()
    {
        auto other = occupyPort();
        QVERIFY(other);
        SimulatedEngine simulated;
        QList<int> seen;
        connect(&simulated, &Engine::inputSignalChanged, this, [&seen](int, int value) { seen.append(value); });

        simulated.addInput(listenerOn(1, other->localPort()));
        QTRY_VERIFY_WITH_TIMEOUT(seen.size() >= 2, RecoverTimeoutMs);
        QCOMPARE(seen, (QList<int>{int(InputSignal::Connecting), int(InputSignal::PortInUse)}));
        QTest::qWait(ListenerPortProbe::RetryMs + 500); // conferiu de novo: ainda ocupada, sem repetir
        QCOMPARE(seen.size(), 2);

        other.reset(); // o outro programa fechou
        QTRY_COMPARE_WITH_TIMEOUT(seen.constLast(), int(InputSignal::Connecting), RecoverTimeoutMs);
    }

    // "Escutar em" numa rede que não é deste computador: Connecting e, na conferência seguinte,
    // AddressMissing, sem repetir enquanto continuar assim.
    void simulatedEngineReportsMissingAddress()
    {
        SimulatedEngine simulated;
        QList<int> seen;
        connect(&simulated, &Engine::inputSignalChanged, this, [&seen](int, int value) { seen.append(value); });

        simulated.addInput(listenerOn(1, StreamSource::DefaultListenerPort, MissingAddress));
        QTRY_VERIFY_WITH_TIMEOUT(seen.size() >= 2, RecoverTimeoutMs);
        QCOMPARE(seen, (QList<int>{int(InputSignal::Connecting), int(InputSignal::AddressMissing)}));
        QTest::qWait(ListenerPortProbe::RetryMs + 500);
        QCOMPARE(seen.size(), 2);
    }

    // A prévia do "Adicionar input" refeita (outra latência) com a porta ainda ocupada: o motor
    // avisa a falha de novo (a tela tinha voltado a "conectando" com a fonte nova).
    void simulatedDraftRepushedReportsAgain()
    {
        auto other = occupyPort();
        QVERIFY(other);
        SimulatedEngine simulated;
        QList<int> seen;
        connect(&simulated, &Engine::inputSignalChanged, this, [&seen](int key, int value) {
            if (key == DraftThumbnailKey)
                seen.append(value);
        });
        const Input draft = listenerOn(DraftThumbnailKey, other->localPort());
        simulated.setDraftPreview(draft);
        QTRY_COMPARE_WITH_TIMEOUT(seen.size(), 2, RecoverTimeoutMs);
        QCOMPARE(seen.constLast(), int(InputSignal::PortInUse));

        seen.clear();
        simulated.setDraftPreview(draft);
        QTRY_VERIFY_WITH_TIMEOUT(seen.contains(int(InputSignal::PortInUse)), RecoverTimeoutMs);
        QCOMPARE(seen.constLast(), int(InputSignal::PortInUse));
    }
};

QTEST_MAIN(TestPortInUse)
#include "tst_portinuse.moc"
