#include "ApiState.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "InputSecrets.h"
#include "InputSignalWatch.h"
#include "InputSignalWebhookEvents.h"
#include "InputsController.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "RecordingController.h"
#include "StreamSource.h"
#include "StreamUrl.h"
#include "StreamUrls.h"
#include "StreamingController.h"
#include "SwitcherController.h"
#include "TransitionsController.h"
#include "WebhookEvents.h"

#include <QJsonArray>
#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Input Stream fora do domínio: o sinal medido pelo motor chega ao modelo, "caiu" e "voltou"
// seguem a regra do InputSignalWatch, viram webhooks e aparecem no state da API; a senha do SRT
// vai ao cofre (nunca ao rascunho do QML) e a cópia de um input ganha a própria chave.
class TestInputSignals : public QObject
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
    MemorySecretStore *store = nullptr;
    InputSecrets *secrets = nullptr;
    QDateTime now = QDateTime(QDate(2026, 11, 22), QTime(19, 0), QTimeZone::UTC);

    static QVariantMap streamDraft(const QString &name, const QString &passphrase = {})
    {
        QVariantMap draft{
            {QStringLiteral("kind"), int(InputKind::Stream)},
            {QStringLiteral("name"), name},
            {QStringLiteral("settings"), StreamSource::listenerDefault().toSettings()},
        };
        if (!passphrase.isEmpty())
            draft.insert(QStringLiteral("passphrase"), passphrase);
        return draft;
    }

    static QString secretIdOf(const Input &input) { return input.settings.value(QStringLiteral("secretId")).toString(); }

    int addStream(const QString &passphrase = {}) { return library->add(streamDraft(QStringLiteral("Sala 2"), passphrase)); }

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
        store = new MemorySecretStore;
        secrets = new InputSecrets(store);
        library->setSecrets(secrets);
        watch = new InputSignalWatch(engine, inputs, [this] { return now; }, this);
    }

    void cleanup()
    {
        for (QObject *each : std::initializer_list<QObject *>{watch, library, overlays, switcher, transitions, inputs, engine})
            delete each;
        delete secrets;
        delete store;
    }

    void engineSignalReachesTheModelRole()
    {
        const int id = addStream();
        QSignalSpy changed(inputs, &QAbstractItemModel::dataChanged);
        signal(id, InputSignal::Live);
        QCOMPARE(inputs->signalOf(id), int(InputSignal::Live));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(changed.first().at(2).value<QList<int>>(), QList<int>{InputModel::SignalRole});
        signal(id, InputSignal::Live); // igual: sem aviso
        QCOMPARE(changed.size(), 1);
        QCOMPARE(inputs->data(inputs->index(0), InputModel::SignalRole).toInt(), int(InputSignal::Live));
    }

    void unknownIdsAndTheDraftAreIgnored()
    {
        QSignalSpy changed(inputs, &QAbstractItemModel::dataChanged);
        signal(DraftThumbnailKey, InputSignal::Live);
        signal(99, InputSignal::Lost);
        QCOMPARE(changed.size(), 0);
    }

    void lostOnlyAfterLiveAndRestoredWithDowntime()
    {
        const int id = addStream();
        QSignalSpy lost(watch, &InputSignalWatch::signalLost);
        QSignalSpy restored(watch, &InputSignalWatch::signalRestored);

        signal(id, InputSignal::Connecting);
        signal(id, InputSignal::Live); // primeira conexão: não é "voltou"
        QCOMPARE(restored.size(), 0);

        signal(id, InputSignal::Lost);
        QCOMPARE(lost.size(), 1);
        now = now.addSecs(42);
        signal(id, InputSignal::Connecting); // "Reconectar" refaz a fonte: continua fora
        signal(id, InputSignal::Live);
        QCOMPARE(restored.size(), 1);
        QCOMPARE(restored.first().at(1).toLongLong(), 42'000);
    }

    void neverConnectedDoesNotCountAsLost()
    {
        const int id = addStream();
        QSignalSpy lost(watch, &InputSignalWatch::signalLost);
        signal(id, InputSignal::Connecting);
        signal(id, InputSignal::Lost);
        QCOMPARE(lost.size(), 0);
    }

    void removedInputIsForgotten()
    {
        const int id = addStream();
        signal(id, InputSignal::Live);
        signal(id, InputSignal::Lost);
        QSignalSpy restored(watch, &InputSignalWatch::signalRestored);
        library->remove(id);
        signal(id, InputSignal::Live);
        QCOMPARE(restored.size(), 0);
    }

    void webhookPayloads()
    {
        const int id = addStream();
        InputSignalWebhookEvents events(watch, inputs);
        QSignalSpy occurred(&events, &InputSignalWebhookEvents::occurred);
        signal(id, InputSignal::Live);
        signal(id, InputSignal::Lost);
        now = now.addSecs(7);
        signal(id, InputSignal::Live);

        QCOMPARE(occurred.size(), 2);
        QCOMPARE(occurred.at(0).at(0).toString(), QStringLiteral("input.signal_lost"));
        const QJsonObject lostData = occurred.at(0).at(1).toJsonObject();
        QCOMPARE(lostData.value(QStringLiteral("input")).toObject().value(QStringLiteral("type")).toString(),
                 QStringLiteral("stream"));
        QCOMPARE(lostData.value(QStringLiteral("protocol")).toString(), QStringLiteral("srt"));
        QCOMPARE(lostData.value(QStringLiteral("reconnecting")).toBool(), true);
        QCOMPARE(occurred.at(1).at(0).toString(), QStringLiteral("input.signal_restored"));
        QCOMPARE(occurred.at(1).at(1).toJsonObject().value(QStringLiteral("downtime_s")).toInt(), 7);
        QVERIFY(WebhookEvents::isKnown(QStringLiteral("input.signal_lost")));
        QVERIFY(WebhookEvents::isKnown(QStringLiteral("input.signal_restored")));
    }

    void apiStateShowsTheSignalOfStreamsOnly()
    {
        StreamingController streaming(store, keepChosenMix);
        RecordingController recording([] { return QStringLiteral("Evento"); }, {}, keepChosenMix);
        OutputController output(engine, &streaming, &recording);
        MediaController media(engine, inputs);
        ApiState state({inputs, switcher, overlays, &output, &media});
        const int id = addStream();
        QSignalSpy events(&state, &ApiState::eventOccurred);

        signal(id, InputSignal::Live);
        QCOMPARE(events.size(), 1);
        QCOMPARE(events.first().at(0).toString(), QStringLiteral("inputs"));
        const QJsonObject input = state.state().value(QStringLiteral("inputs")).toArray().first().toObject();
        QCOMPARE(input.value(QStringLiteral("signal")).toString(), QStringLiteral("live"));

        Input camera;
        camera.id = 50;
        camera.kind = InputKind::Camera;
        inputs->append(camera);
        const QJsonObject cameraJson = state.state().value(QStringLiteral("inputs")).toArray().last().toObject();
        QVERIFY(!cameraJson.contains(QStringLiteral("signal")));
    }

    void passphraseGoesToTheVaultUnderItsOwnKey()
    {
        const int id = addStream(QStringLiteral("senha-do-evento"));
        const Input *input = inputs->find(id);
        QVERIFY(input);
        const QString secretId = secretIdOf(*input);
        QVERIFY(!secretId.isEmpty());
        QCOMPARE(store->read(InputSecrets::keyFor(secretId)), QStringLiteral("senha-do-evento"));
        QCOMPARE(input->secret, QStringLiteral("senha-do-evento"));
        QVERIFY(!library->draftFor(id).contains(QStringLiteral("passphrase")));
    }

    void editingWithoutPassphraseKeepsIt()
    {
        const int id = addStream(QStringLiteral("senha-do-evento"));
        QVariantMap draft = library->draftFor(id);
        draft.insert(QStringLiteral("name"), QStringLiteral("Sala 2 · infantil"));
        QVERIFY(library->update(id, draft));
        QCOMPARE(inputs->find(id)->secret, QStringLiteral("senha-do-evento"));
        QVERIFY(engine->updatedInputs.isEmpty()); // só o nome: a conexão não é refeita
    }

    void clearingThePassphraseRemovesItFromTheVault()
    {
        const int id = addStream(QStringLiteral("senha-do-evento"));
        const QString key = InputSecrets::keyFor(secretIdOf(*inputs->find(id)));
        QVariantMap draft = library->draftFor(id);
        draft.insert(QStringLiteral("passphrase"), QString());
        QVERIFY(library->update(id, draft));
        QVERIFY(store->read(key).isEmpty());
        QVERIFY(inputs->find(id)->secret.isEmpty());
        QCOMPARE(engine->updatedInputs, QList<InputId>{id}); // sem senha: reconecta
    }

    void duplicateGetsItsOwnKeyWithTheSamePassphrase()
    {
        const int id = addStream(QStringLiteral("senha-do-evento"));
        const int copy = library->duplicate(id);
        QVERIFY(copy > 0);
        const QString original = secretIdOf(*inputs->find(id));
        const QString copied = secretIdOf(*inputs->find(copy));
        QVERIFY(!copied.isEmpty());
        QVERIFY(copied != original);
        QCOMPARE(store->read(InputSecrets::keyFor(copied)), QStringLiteral("senha-do-evento"));
        // A cópia de um listener escuta na próxima porta livre.
        QCOMPARE(StreamSource::fromSettings(inputs->find(copy)->settings).url, QStringLiteral("srt://0.0.0.0:9001"));
    }

    void duplicateKeepsTheAddressExceptThePort()
    {
        QVariantMap draft = streamDraft(QStringLiteral("Centro"));
        StreamSource stream = StreamSource::listenerDefault();
        stream.url = QStringLiteral("srt://192.168.0.5:9000?streamid=igreja-centro");
        draft.insert(QStringLiteral("settings"), stream.toSettings());
        const int id = library->add(draft);
        QVERIFY(id > 0);
        const int copy = library->duplicate(id);
        QVERIFY(copy > 0);
        QCOMPARE(StreamSource::fromSettings(inputs->find(copy)->settings).url,
                 QStringLiteral("srt://192.168.0.5:9001?streamid=igreja-centro"));
    }

    void typingAPassphraseInThePanelKeepsOneKey()
    {
        const int id = addStream();
        QVariantMap draft = library->draftFor(id); // o painel copia o rascunho uma vez só
        draft.insert(QStringLiteral("passphrase"), QStringLiteral("senha-do-evento"));
        QVERIFY(library->update(id, draft));
        const QString secretId = secretIdOf(*inputs->find(id));
        QVERIFY(!secretId.isEmpty());
        draft.insert(QStringLiteral("name"), QStringLiteral("Sala 2 · infantil")); // o mesmo rascunho de novo
        QVERIFY(library->update(id, draft));
        QCOMPARE(secretIdOf(*inputs->find(id)), secretId);
        QCOMPARE(engine->updatedInputs, QList<InputId>{id}); // só a senha nova reconectou
    }

    void unreadPassphraseIsNotErasedByAnEdit()
    {
        const int id = addStream(QStringLiteral("senha-do-evento"));
        Input unread = *inputs->find(id); // Keychain negado ao abrir: a senha não veio
        unread.secret.clear();
        inputs->replace(unread);
        QVariantMap draft = library->draftFor(id);
        draft.insert(QStringLiteral("name"), QStringLiteral("Sala 2 · infantil"));
        QVERIFY(library->update(id, draft));
        QCOMPARE(store->read(InputSecrets::keyFor(secretIdOf(unread))), QStringLiteral("senha-do-evento"));
    }

    void forkGivesEveryPassphraseANewKey()
    {
        const int withSecret = addStream(QStringLiteral("senha-do-evento"));
        StreamSource other = StreamSource::listenerDefault();
        other.url = StreamUrl::listenerUrl(9001);
        QVariantMap draft = streamDraft(QStringLiteral("Sem senha"));
        draft.insert(QStringLiteral("settings"), other.toSettings());
        QVERIFY(library->add(draft) > 0);
        const QString before = secretIdOf(*inputs->find(withSecret));

        const QList<Input> forked = secrets->fork(inputs->inputs());
        QCOMPARE(forked.size(), 1);
        const QString after = secretIdOf(forked.first());
        QVERIFY(!after.isEmpty() && after != before);
        QCOMPARE(store->read(InputSecrets::keyFor(after)), QStringLiteral("senha-do-evento"));
        QCOMPARE(store->read(InputSecrets::keyFor(before)), QStringLiteral("senha-do-evento")); // o preset antigo
    }

    void newListenerStartsOnAFreePort()
    {
        QVERIFY(addStream() > 0); // 9000
        const QVariantMap draft = library->newDraft(int(InputKind::Stream));
        QCOMPARE(StreamSource::fromSettings(draft.value(QStringLiteral("settings")).toMap()).url,
                 QStringLiteral("srt://0.0.0.0:9001"));
        QCOMPARE(library->check(draft), QString());
        QCOMPARE(library->freeListenerPort(-1), 9001);
        QCOMPARE(library->freeListenerPort(inputs->inputs().first().id), 9000); // a do próprio input
    }

    void udpListenerCannotTakeAnSrtPort()
    {
        QVERIFY(addStream() > 0);
        QVariantMap draft = streamDraft(QStringLiteral("UDP"));
        StreamSource udp;
        udp.url = QStringLiteral("udp://@:9000");
        draft.insert(QStringLiteral("settings"), udp.toSettings());
        QCOMPARE(library->add(draft), int(NoInput));
        QVERIFY(library->lastError().contains(QStringLiteral("9000")));
    }

    void senderUrlKeepsTheStreamId()
    {
        StreamUrls urls;
        const QString sender = urls.senderUrl(QStringLiteral("192.168.0.10"),
                                              QStringLiteral("srt://0.0.0.0:9000?streamid=sala"), 200);
        QVERIFY2(sender.startsWith(QStringLiteral("srt://192.168.0.10:9000?")), qPrintable(sender));
        QVERIFY(sender.contains(QStringLiteral("streamid=sala")));
        QVERIFY(sender.contains(QStringLiteral("mode=caller")));
    }

    void openingAPresetReadsPassphrasesFromTheVault()
    {
        StreamSource stream = StreamSource::listenerDefault();
        stream.secretId = QStringLiteral("abc");
        store->write(InputSecrets::keyFor(stream.secretId), QStringLiteral("senha-do-evento"));
        Input input;
        input.kind = InputKind::Stream;
        input.settings = stream.toSettings();
        QList<Input> list{input};
        secrets->fill(list);
        QCOMPARE(list.first().secret, QStringLiteral("senha-do-evento"));
    }

    void invalidPassphraseIsRefused()
    {
        QCOMPARE(addStream(QStringLiteral("curta")), int(NoInput));
        QVERIFY(library->lastError().contains(QStringLiteral("10 a 79")));
    }

    void twoListenersCannotShareAPort()
    {
        const int first = addStream();
        QVERIFY(first > 0);
        QCOMPARE(addStream(), int(NoInput));
        QVERIFY(library->lastError().contains(QStringLiteral("9000")));
        QVariantMap draft = library->draftFor(first); // editar o próprio input não conflita com ele
        draft.insert(QStringLiteral("name"), QStringLiteral("Sala 3"));
        QVERIFY(library->update(first, draft));
        // Nem numa interface diferente ("Escutar em"): a porta é uma só para o 4clip.
        QVariantMap other = streamDraft(QStringLiteral("Wi-Fi"));
        StreamSource stream = StreamSource::listenerDefault();
        stream.url = QStringLiteral("srt://192.168.0.34:9000");
        other.insert(QStringLiteral("settings"), stream.toSettings());
        QCOMPARE(library->add(other), int(NoInput));
        QVERIFY(library->lastError().contains(QStringLiteral("9000")));
    }

    void receiveAudioChangesInPlace()
    {
        const int id = addStream();
        QVariantMap draft = library->draftFor(id);
        QVariantMap settings = draft.value(QStringLiteral("settings")).toMap();
        settings.insert(QStringLiteral("receiveAudio"), false);
        draft.insert(QStringLiteral("settings"), settings);
        QVERIFY(library->update(id, draft));
        QVERIFY(engine->updatedInputs.isEmpty()); // o stream não reconecta
        QCOMPARE(engine->streamAudioCalls, (QList<QPair<InputId, bool>>{{id, false}}));
        QVERIFY(!StreamSource::fromSettings(inputs->find(id)->settings).receiveAudio);

        // Áudio e endereço juntos: só refaz a fonte, que já nasce com o áudio das settings.
        engine->streamAudioCalls.clear();
        settings.insert(QStringLiteral("receiveAudio"), true);
        settings.insert(QStringLiteral("url"), StreamUrl::listenerUrl(9005));
        draft.insert(QStringLiteral("settings"), settings);
        QVERIFY(library->update(id, draft));
        QCOMPARE(engine->updatedInputs, QList<InputId>{id});
        QVERIFY(engine->streamAudioCalls.isEmpty());
    }

    void reconnectRebuildsOnlyStreams()
    {
        const int id = addStream();
        library->reconnect(id);
        QCOMPARE(engine->updatedInputs, QList<InputId>{id});
        Input camera;
        camera.id = 60;
        camera.kind = InputKind::Camera;
        inputs->append(camera);
        library->reconnect(60);
        library->reconnect(999);
        QCOMPARE(engine->updatedInputs, QList<InputId>{id});
    }

    void newDraftStartsAsSrtListener()
    {
        const QVariantMap draft = library->newDraft(int(InputKind::Stream));
        const StreamSource stream = StreamSource::fromSettings(draft.value(QStringLiteral("settings")).toMap());
        QCOMPARE(stream.url, QStringLiteral("srt://0.0.0.0:9000"));
        QCOMPARE(stream.srtMode, StreamSource::SrtMode::Listener);
        QCOMPARE(library->check(draft), QString());
    }
};

QTEST_GUILESS_MAIN(TestInputSignals)
#include "tst_inputsignals.moc"
