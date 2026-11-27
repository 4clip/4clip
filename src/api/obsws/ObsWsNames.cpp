#include "ObsWsNames.h"

#include "AudioModel.h"
#include "InputModel.h"

#include <QSet>
#include <QUuid>

namespace fourclip {

namespace {

// Espaço de nomes fixo dos UUIDs v5 do 4clip no obs-websocket (não mude: os clientes guardam).
const QUuid NamespaceUuid(QStringLiteral("{6f1c0e3a-5b8e-4f4c-9a52-7d2a1b3c4e5f}"));

} // namespace

ObsWsNames::ObsWsNames(const QStringList &names, const QStringList &keys)
{
    QSet<QString> taken(names.cbegin(), names.cend()); // um nome original nunca é tirado do dono
    QSet<QString> claimed;
    for (qsizetype row = 0; row < names.size(); ++row) {
        const QString &name = names.at(row);
        const QString unique = claimed.contains(name) ? freeName(name, int(row) + 1, taken) : name;
        claimed.insert(unique);
        taken.insert(unique);
        m_entries.append({int(row), unique, uuid(keys.at(row))});
    }
}

// "nome (N)" com o primeiro N, a partir de `number`, que nenhuma linha usa.
QString ObsWsNames::freeName(const QString &name, int number, const QSet<QString> &taken)
{
    for (;; ++number) {
        const QString candidate = QStringLiteral("%1 (%2)").arg(name).arg(number);
        if (!taken.contains(candidate))
            return candidate;
    }
}

ObsWsNames ObsWsNames::scenes(const InputModel &inputs)
{
    QStringList names;
    QStringList keys;
    for (const Input &input : inputs.inputs()) {
        names.append(input.name);
        keys.append(QStringLiteral("input:%1").arg(input.id));
    }
    return {names, keys};
}

ObsWsNames ObsWsNames::transitions(const QStringList &buttonNames)
{
    QStringList keys;
    for (const QString &name : buttonNames)
        keys.append(QStringLiteral("transition:%1").arg(name));
    return {buttonNames, keys};
}

ObsWsNames ObsWsNames::audioInputs(const AudioModel *audio)
{
    QStringList names;
    QStringList keys;
    const QList<AudioChannel> channels = audio ? audio->channels() : QList<AudioChannel>();
    for (qsizetype row = 0; row < channels.size(); ++row) {
        names.append(channels.at(row).name);
        // Pelo id do canal: o uuid não muda quando outro canal sai do mixer.
        keys.append(QStringLiteral("audio:%1").arg(channels.at(row).id));
    }
    return {names, keys};
}

int ObsWsNames::find(const QString &name, const QString &uuid) const
{
    for (const Entry &entry : m_entries) {
        if (uuid.isEmpty() ? entry.name == name : entry.uuid == uuid)
            return entry.row;
    }
    return -1;
}

const ObsWsNames::Entry *ObsWsNames::at(int row) const
{
    return row >= 0 && row < m_entries.size() ? &m_entries.at(row) : nullptr;
}

QString ObsWsNames::uuid(const QString &key)
{
    return QUuid::createUuidV5(NamespaceUuid, key).toString(QUuid::WithoutBraces);
}

} // namespace fourclip
