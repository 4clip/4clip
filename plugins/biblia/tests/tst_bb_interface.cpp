#include "HubFixture.h"

#include "BibleBinding.h"
#include "BiblePicker.h"
#include "QueueDraft.h"
#include "BibliaPlugin.h"
#include "VerseFinder.h"

#include <QFile>
#include <QTest>

using namespace fourclip;
using namespace fourclip::biblia;
using namespace fourclip::biblia::test;

namespace {

// O que o "Abrir" de um resultado da busca faz no ReferenceSearch.qml (função open): livro,
// capítulo, começo e fim, nessa ordem.
void openLikeTheSearch(BiblePicker &picker, const QVariantMap &passage)
{
    picker.setBookCode(passage.value(QStringLiteral("book")).toString());
    picker.setChapter(passage.value(QStringLiteral("chapter")).toInt());
    picker.setStart(passage.value(QStringLiteral("start")).toInt());
    picker.setEnd(passage.value(QStringLiteral("end")).toInt());
}

bool isResource(const QUrl &url)
{
    return url.scheme() == QLatin1String("qrc") && QFile::exists(QLatin1Char(':') + url.path());
}

} // namespace

// O contrato entre o QML do plugin (qml/) e o C++: os arquivos que o plugin registra existem no
// módulo FourclipBiblia, o formulário grava o settings.state que o plugin lê, e a sequência que o
// QML usa para abrir um resultado da busca escolhe só aquele versículo.
class InterfaceTest : public QObject
{
    Q_OBJECT

private slots:
    void registeredQmlFilesAreInTheModule()
    {
        qputenv("FOURCLIP_BIBLIA_URL", "http://127.0.0.1:1"); // a lista de versões falha na hora, sem rede
        plugincommon::test::FakeHost host;
        BibliaPlugin plugin;
        plugin.activate(host);
        QCOMPARE(host.types.size(), 1);
        const plugin::InputType &type = host.types.constFirst();
        QVERIFY2(isResource(type.formQml), qPrintable(type.formQml.toString()));
        QVERIFY2(isResource(type.tabQml), qPrintable(type.tabQml.toString()));
        QVERIFY2(isResource(host.settingsPage), qPrintable(host.settingsPage.toString()));
        QVERIFY2(isResource(host.window), qPrintable(host.window.toString()));
        plugin.deactivate();
    }

    // Como o BibleForm.qml grava: firstPassage com `verse` e queueAdd com o rótulo da tela
    // (`label`), que o plugin ignora.
    void formStateIsWhatThePluginReads()
    {
        QVariantMap first = psalm23(1, 3).toMap();
        first.insert(QStringLiteral("verse"), 2);
        QVariantMap queued = john3().toMap();
        queued.insert(QStringLiteral("label"), QStringLiteral("João 3:16–18 · BT"));
        const QVariantMap style{{QStringLiteral("model"), QStringLiteral("camera")},
                                {QStringLiteral("reference"), QStringLiteral("bottom")},
                                {QStringLiteral("split"), false},
                                {QStringLiteral("oneVerse"), false},
                                {QStringLiteral("showVersion"), true}};
        const BibleBinding binding = BibleBinding::fromState({{QStringLiteral("style"), style},
                                                              {QStringLiteral("firstPassage"), first},
                                                              {QStringLiteral("queueAdd"), QVariantList{queued}}});
        QCOMPARE(binding.firstPassage, psalm23(1, 3));
        QCOMPARE(binding.firstVerse, 2);
        QCOMPARE(binding.queueAdd.size(), 1);
        QCOMPARE(binding.queueAdd.constFirst(), john3());
        QVERIFY(binding.style.model == DisplayStyle::Model::OverCamera);
        QVERIFY(binding.style.reference == DisplayStyle::ReferencePlace::Bottom);
        QVERIFY(!binding.style.split);
        QVERIFY(!binding.style.oneVerse);
        QVERIFY(binding.style.showVersion);
        QCOMPARE(binding.style.toMap(), style); // o DisplayOptions.qml grava as mesmas chaves
    }

    // Passagem ainda não válida (versão carregando): o formulário grava firstPassage vazio, e o
    // plugin usa a leitura do preset.
    // "Pôr na fila" do formulário: sem o versículo da prévia, com rótulo, sem repetir a passagem
    // (comparada como Passage, não campo a campo no JS); remover confere o índice.
    void queueDraftAddsAndRemoves()
    {
        const QueueDraft draft;
        QVariantMap picked = psalm23(1, 3).toMap();
        picked.insert(QStringLiteral("verse"), 2);
        QVariantList pending = draft.added({}, picked, QStringLiteral("Salmos 23:1–3 · BT"));
        QCOMPARE(pending.size(), 1);
        const QVariantMap entry = pending.constFirst().toMap();
        QVERIFY(!entry.contains(QStringLiteral("verse")));
        QCOMPARE(entry.value(QStringLiteral("label")).toString(), QStringLiteral("Salmos 23:1–3 · BT"));
        QCOMPARE(Passage::fromMap(entry), psalm23(1, 3));

        QCOMPARE(draft.added(pending, psalm23(1, 3).toMap(), QStringLiteral("outro rótulo")).size(), 1);
        QCOMPARE(draft.added(pending, QVariantMap(), QString()).size(), 1); // nada escolhido
        pending = draft.added(pending, john3().toMap(), QStringLiteral("João"));
        QCOMPARE(pending.size(), 2);

        QCOMPARE(draft.removed(pending, 5), pending);
        QCOMPARE(draft.removed(pending, -1), pending);
        const QVariantList left = draft.removed(pending, 0);
        QCOMPARE(left.size(), 1);
        QCOMPARE(Passage::fromMap(left.constFirst().toMap()), john3());
    }

    void initialVersionPrefersTheChosenOneIfStillInstalled()
    {
        const QueueDraft draft;
        const QVariantList installed{QVariantMap{{QStringLiteral("id"), QStringLiteral("a")}},
                                     QVariantMap{{QStringLiteral("id"), QStringLiteral("b")}}};
        QCOMPARE(draft.initialVersion(installed, QStringLiteral("b")), QStringLiteral("b"));
        QCOMPARE(draft.initialVersion(installed, QStringLiteral("removida")), QStringLiteral("a"));
        QCOMPARE(draft.initialVersion(installed, QString()), QStringLiteral("a"));
        QVERIFY(draft.initialVersion({}, QStringLiteral("b")).isEmpty());
    }

    void emptyFirstPassageMeansTheCurrentReading()
    {
        const BibleBinding binding = BibleBinding::fromState({{QStringLiteral("firstPassage"), QVariantMap()},
                                                              {QStringLiteral("style"), QVariantMap()}});
        QVERIFY(!binding.firstPassage.isValid());
        QVERIFY(!binding.hasDraftAdds());
        QVERIFY(binding.style == DisplayStyle());
    }

    void searchResultOpensOnlyThatVerse()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        BiblePicker picker;
        picker.setLibrary(f.versions.get());
        picker.setVersionId(Mini);
        QVERIFY(picker.goTo(QStringLiteral("4 Macabeus 8:27")));

        VerseFinder finder;
        finder.setLibrary(f.versions.get());
        finder.setVersionId(Mini);
        finder.setQuery(QStringLiteral("salmo"));
        QTRY_COMPARE(finder.count(), 5); // Salmos 23: 1, 2, 3, 5 e 6
        QVERIFY(finder.passageAt(-1).isEmpty());
        QVERIFY(finder.passageAt(finder.count()).isEmpty());

        openLikeTheSearch(picker, finder.passageAt(3)); // Salmos 23:5
        QCOMPARE(picker.bookCode(), QStringLiteral("PSA"));
        QCOMPARE(picker.chapter(), 23);
        QCOMPARE(picker.start(), 5);
        QCOMPARE(picker.end(), 5);
        QCOMPARE(picker.current(), 5);
        QCOMPARE(picker.reference(), QStringLiteral("Salmos 23:5"));

        // Mesmo capítulo com uma faixa maior escolhida: a faixa vira só o resultado.
        QVERIFY(picker.goTo(QStringLiteral("Sl 23.1-6")));
        openLikeTheSearch(picker, finder.passageAt(1)); // Salmos 23:2
        QCOMPARE(picker.start(), 2);
        QCOMPARE(picker.end(), 2);
        QCOMPARE(picker.passage().value(QStringLiteral("verse")).toInt(), 2);
    }

    // Versículo combinado (28–29): o resultado abre o registro inteiro.
    void combinedVerseOpensWhole()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        BiblePicker picker;
        picker.setLibrary(f.versions.get());
        picker.setVersionId(Mini);
        const QVariantMap combined = Passage{Mini, QStringLiteral("4MA"), 8, 28, 29}.toMap();
        openLikeTheSearch(picker, combined);
        QCOMPARE(picker.start(), 28);
        QCOMPARE(picker.end(), 29);
        QCOMPARE(picker.reference(), QStringLiteral("4 Macabeus 8:28–29"));
    }
};

QTEST_MAIN(InterfaceTest)
#include "tst_bb_interface.moc"
