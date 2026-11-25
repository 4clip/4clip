#include "AssistantKey.h"

#include "SecretStore.h"

namespace fourclip {

namespace {

const QString VisiblePrefix = QStringLiteral("sk-ant-");

} // namespace

AssistantKey::AssistantKey(SecretStore *secrets)
    : m_secrets(secrets)
{
    Q_ASSERT(secrets);
}

QString AssistantKey::value() const
{
    return m_secrets->read(SecretName);
}

bool AssistantKey::save(const QString &key)
{
    const QString trimmed = key.trimmed();
    if (trimmed.isEmpty()) {
        clear();
        return true;
    }
    return m_secrets->write(SecretName, trimmed);
}

void AssistantKey::clear()
{
    m_secrets->remove(SecretName);
}

QString AssistantKey::masked() const
{
    const QString key = value();
    if (key.isEmpty())
        return {};
    const QString prefix = key.startsWith(VisiblePrefix) ? VisiblePrefix : QString();
    return prefix + QStringLiteral("…") + key.right(VisibleTail);
}

} // namespace fourclip
