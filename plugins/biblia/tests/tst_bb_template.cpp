#include "BibliaPlugin.h"
#include "ProjectTemplates.h"

#include <QTest>

#include <algorithm>

using namespace fourclip;
using namespace fourclip::biblia;

// O core repete em texto o id do plugin e o tipo do input (o modelo "Culto" não depende do
// plugin). Este teste liga as duas cópias: se o tipo mudar de nome no plugin, o modelo passaria
// a criar um input de plugin desconhecido sem erro em lugar nenhum.
class TemplateTest : public QObject
{
    Q_OBJECT

private slots:
    void churchTemplateSlotNamesTheBibleInput()
    {
        const QList<TemplatePluginSlot> templateSlots = ProjectTemplates::pluginSlots(QStringLiteral("church"));
        const auto slot = std::find_if(templateSlots.cbegin(), templateSlots.cend(), [](const TemplatePluginSlot &s) {
            return s.plugin == BibliaPlugin::Id;
        });
        QVERIFY(slot != templateSlots.cend());
        QCOMPARE(slot->type, BibliaPlugin::BibleType);
        QCOMPARE(BibliaPlugin().manifest().id, BibliaPlugin::Id);
    }
};

QTEST_MAIN(TemplateTest)
#include "tst_bb_template.moc"
