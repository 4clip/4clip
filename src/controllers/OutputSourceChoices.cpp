#include "OutputSourceChoices.h"

#include "InputModel.h"
#include "OutputSource.h"

#include <QVariantMap>

namespace fourclip::OutputSourceChoices {

namespace {

QVariantMap fixedChoice(const OutputSource &source)
{
    return {{QStringLiteral("id"), source.key()}, {QStringLiteral("kind"), source.key()}};
}

} // namespace

QVariantList build(const InputModel &inputs, Multiview multiview)
{
    QVariantList choices{fixedChoice(OutputSource::program()), fixedChoice(OutputSource::preview())};
    if (multiview == Multiview::Include)
        choices.append(fixedChoice(OutputSource::multiview()));
    const QList<Input> &list = inputs.inputs();
    for (int i = 0; i < list.size(); ++i) {
        choices.append(QVariantMap{{QStringLiteral("id"), OutputSource::ofInput(list.at(i).id).key()},
                                   {QStringLiteral("kind"), QStringLiteral("input")},
                                   {QStringLiteral("number"), i + 1},
                                   {QStringLiteral("name"), list.at(i).name}});
    }
    choices.append(fixedChoice(OutputSource::none()));
    return choices;
}

bool affectsChoices(const QList<int> &roles)
{
    return roles.isEmpty() || roles.contains(InputModel::NameRole) || roles.contains(InputModel::NumberRole);
}

} // namespace fourclip::OutputSourceChoices
