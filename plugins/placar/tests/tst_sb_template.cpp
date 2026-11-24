#include "PlacarPlugin.h"
#include "ProjectTemplates.h"

#include <QTest>

using namespace airo;
using namespace airo::placar;

// O core repete em texto o id do plugin e o tipo do input (o modelo "Evento esportivo" não
// depende do plugin). Este teste liga as duas cópias: se o tipo mudar de nome no plugin, o
// modelo passaria a criar um input de plugin desconhecido sem erro em lugar nenhum.
class TemplateTest : public QObject
{
    Q_OBJECT

private slots:
    void sportsTemplateSlotNamesThePlacarInput()
    {
        const QList<TemplatePluginSlot> templateSlots = ProjectTemplates::pluginSlots(QStringLiteral("sports"));
        QCOMPARE(templateSlots.size(), 1);
        QCOMPARE(templateSlots.constFirst().plugin, PlacarPlugin::Id);
        QCOMPARE(templateSlots.constFirst().type, PlacarPlugin::ScoreboardType);
        QCOMPARE(PlacarPlugin().manifest().id, PlacarPlugin::Id);
    }
};

QTEST_MAIN(TemplateTest)
#include "tst_sb_template.moc"
