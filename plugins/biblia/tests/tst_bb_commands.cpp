#include "HubFixture.h"

#include "Actions.h"
#include "BibleCommands.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::biblia;
using namespace fourclip::biblia::test;

namespace {

QVariantMap reference(const QString &text, const QString &version = {})
{
    QVariantMap params{{Actions::ReferenceParam, text}};
    if (!version.isEmpty())
        params.insert(Actions::VersionParam, version);
    return params;
}

} // namespace

// Ações com parâmetros da API do 4clip (BibleCommands): referência digitada, versão por id ou
// sigla, fila e versículo.
class CommandsTest : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<HubFixture> m_f;
    std::unique_ptr<BibleCommands> m_commands;

private slots:
    void init()
    {
        m_f = std::make_unique<HubFixture>();
        QVERIFY(m_f->loadMini());
        m_f->addInputs(1);
        m_commands = std::make_unique<BibleCommands>(m_f->hub.get(), m_f->versions.get(), m_f->store.get());
    }

    void cleanup()
    {
        m_commands.reset();
        m_f.reset();
    }

    void knowsWhichActionsTakeParameters()
    {
        QVERIFY(BibleCommands::handles(Actions::Open));
        QVERIFY(BibleCommands::handles(Actions::QueueAdd));
        QVERIFY(BibleCommands::handles(Actions::QueueRemove));
        QVERIFY(BibleCommands::handles(Actions::QueueMove));
        QVERIFY(BibleCommands::handles(Actions::Verse));
        QVERIFY(!BibleCommands::handles(Actions::Next));
    }

    void opensByReferenceWithVersionByAbbreviationOrId()
    {
        QVERIFY(m_commands->run(Actions::Open, NoInput, reference(QStringLiteral("Sl 23.1-3"), QStringLiteral("bt"))));
        QCOMPARE(m_f->hub->reading().passage(), psalm23(1, 3));
        QVERIFY(m_f->hub->reading().visible());
        QVERIFY(m_commands->run(Actions::Open, 1, reference(QStringLiteral("Jo 3:16"), QStringLiteral("MINI"))));
        QCOMPARE(m_f->hub->reading().passage(), john3(16, 16));
        // Sem versão: a da leitura atual.
        QVERIFY(m_commands->run(Actions::Open, NoInput, reference(QStringLiteral("Salmos 23"))));
        QCOMPARE(m_f->hub->reading().passage(), psalm23(1, 6));
    }

    void badReferenceOrMissingVersionFails()
    {
        QVERIFY(!m_commands->run(Actions::Open, NoInput, reference(QStringLiteral("Xyz 1:1"))));
        QVERIFY(!m_commands->run(Actions::Open, NoInput, reference(QStringLiteral("Sl 23.1"), QStringLiteral("nope"))));
        QVERIFY(!m_commands->run(Actions::Open, NoInput, reference(QStringLiteral("Jo 3:16-4:2"))));
        QVERIFY(!m_commands->run(Actions::Open, 99, reference(QStringLiteral("Sl 23.1")))); // não é Bíblia
        QVERIFY(!m_f->hub->reading().passage().isValid());
    }

    void queueAddRemoveAndMove()
    {
        QVERIFY(m_commands->run(Actions::Open, NoInput, reference(QStringLiteral("Sl 23.1-6"))));
        QVERIFY(m_commands->run(Actions::QueueAdd, NoInput, reference(QStringLiteral("Jo 3.16-18"))));
        QVERIFY(m_commands->run(Actions::QueueAdd, NoInput, reference(QStringLiteral("Jo 3.16-18")))); // já está
        QCOMPARE(m_f->hub->reading().queue().size(), 2);
        QCOMPARE(m_f->hub->reading().queue().at(1), john3());

        QVERIFY(!m_commands->run(Actions::QueueRemove, NoInput, {{Actions::IndexParam, QStringLiteral("0")}})); // a atual
        QVERIFY(!m_commands->run(Actions::QueueRemove, NoInput, {{Actions::IndexParam, QStringLiteral("x")}}));
        QVERIFY(m_commands->run(Actions::QueueMove, NoInput,
            {{Actions::FromParam, QStringLiteral("1")}, {Actions::ToParam, QStringLiteral("0")}}));
        QCOMPARE(m_f->hub->reading().queue().at(0), john3());
        QVERIFY(!m_commands->run(Actions::QueueMove, NoInput,
            {{Actions::FromParam, QStringLiteral("5")}, {Actions::ToParam, QStringLiteral("0")}}));
        QVERIFY(m_commands->run(Actions::QueueRemove, NoInput, {{Actions::IndexParam, QStringLiteral("0")}}));
        QCOMPARE(m_f->hub->reading().queue().size(), 1);
    }

    void verseGoesToTheVerseAndShows()
    {
        QVERIFY(m_commands->run(Actions::Open, NoInput, reference(QStringLiteral("Sl 23"))));
        QVERIFY(m_f->hub->runAction(Actions::Stop, NoInput));
        QVERIFY(m_commands->run(Actions::Verse, NoInput, {{Actions::ValueParam, QStringLiteral("3")}}));
        QCOMPARE(m_f->hub->reading().verse(), 3);
        QVERIFY(m_f->hub->reading().visible());
        QVERIFY(!m_commands->run(Actions::Verse, NoInput, {{Actions::ValueParam, QStringLiteral("40")}}));
        QCOMPARE(m_f->hub->reading().verse(), 3);
    }
};

QTEST_MAIN(CommandsTest)
#include "tst_bb_commands.moc"
