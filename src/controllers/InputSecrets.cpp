#include "InputSecrets.h"

#include "Logging.h"
#include "SecretStore.h"
#include "StreamSource.h"

#include <QCoreApplication>
#include <QUuid>

namespace fourclip {

namespace {

const QString SecretIdKey = QStringLiteral("secretId");

QString secretIdOf(const Input &input)
{
    return input.settings.value(SecretIdKey).toString();
}

} // namespace

InputSecrets::InputSecrets(SecretStore *store)
    : m_store(store)
{
    Q_ASSERT(store);
}

QString InputSecrets::keyFor(const QString &secretId)
{
    return QStringLiteral("inputs/%1/passphrase").arg(secretId);
}

QString InputSecrets::save(Input &input) const
{
    if (input.kind != InputKind::Stream)
        return {};
    if (secretIdOf(input).isEmpty()) {
        if (input.secret.isEmpty())
            return {};
        input.settings.insert(SecretIdKey, QUuid::createUuid().toString(QUuid::WithoutBraces));
    }
    const QString key = keyFor(secretIdOf(input));
    if (input.secret.isEmpty()) {
        m_store->remove(key);
        return {};
    }
    if (m_store->write(key, input.secret))
        return {};
    qCWarning(lcSwitcher) << "Senha do input" << input.id << "não foi gravada no cofre";
    return QCoreApplication::translate("InputSecrets", "Não deu para guardar a senha no cofre do sistema (Keychain).");
}

QList<Input> InputSecrets::fork(const QList<Input> &inputs) const
{
    QList<Input> forked;
    for (Input input : inputs) {
        if (input.kind != InputKind::Stream || secretIdOf(input).isEmpty() || input.secret.isEmpty())
            continue;
        input.settings.remove(SecretIdKey);
        if (save(input).isEmpty())
            forked.append(input);
    }
    return forked;
}

void InputSecrets::fill(QList<Input> &inputs) const
{
    for (Input &input : inputs) {
        const QString secretId = secretIdOf(input);
        if (input.kind == InputKind::Stream && !secretId.isEmpty())
            input.secret = m_store->read(keyFor(secretId));
    }
}

} // namespace fourclip
