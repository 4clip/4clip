#include "TransitionsController.h"

#include "Logging.h"
#include "TransitionEdit.h"

#include <QFileInfo>
#include <QVariantMap>

#include <utility>

namespace fourclip {

TransitionsController::TransitionsController(QObject *parent)
    : TransitionsController([](const QString &file) { return QFileInfo::exists(file); }, parent)
{
}

TransitionsController::TransitionsController(PlayableTransition::FileExists exists, QObject *parent)
    : QObject(parent)
    , m_exists(std::move(exists))
{
    Q_ASSERT(m_exists);
}

// Aplica a mudança, ajusta aos limites e só avisa se o botão mudou de fato.
template<typename Edit>
void TransitionsController::edit(int index, Edit change)
{
    if (!isValidIndex(index))
        return;
    TransitionSpec &button = m_buttons[std::size_t(index)];
    TransitionSpec edited = button;
    change(edited);
    edited = edited.normalized();
    if (edited == button)
        return;
    button = edited;
    emit buttonsChanged();
    emit changed();
}

void TransitionsController::reset(const TransitionButtons &buttons)
{
    TransitionButtons normalized = buttons;
    for (TransitionSpec &button : normalized)
        button = button.normalized();
    if (normalized == m_buttons)
        return;
    m_buttons = normalized;
    emit buttonsChanged();
}

TransitionSpec TransitionsController::button(int index) const
{
    return m_buttons[std::size_t(isValidIndex(index) ? index : 0)];
}

QString TransitionsController::nameAt(int index) const
{
    return names().value(isValidIndex(index) ? index : 0);
}

std::optional<int> TransitionsController::indexNamed(const QString &name) const
{
    return TransitionButtonList::indexNamed(m_buttons, name);
}

void TransitionsController::setButton(int index, const TransitionSpec &spec)
{
    edit(index, [&spec](TransitionSpec &button) { button = spec; });
}

void TransitionsController::swapButtons(int first, int second)
{
    if (!isValidIndex(first) || !isValidIndex(second) || m_buttons[std::size_t(first)] == m_buttons[std::size_t(second)])
        return;
    std::swap(m_buttons[std::size_t(first)], m_buttons[std::size_t(second)]);
    emit buttonsChanged();
    emit changed();
}

TransitionSpec TransitionsController::forAir(const TransitionSpec &configured)
{
    const PlayableTransition playable = PlayableTransition::of(configured, m_exists);
    if (playable.fallback == PlayableTransition::Fallback::MissingVideo) {
        const QString file = QFileInfo(configured.stinger.videoPath).fileName();
        qCWarning(lcSwitcher) << "Vídeo do stinger não encontrado:" << configured.stinger.videoPath;
        emit warning(tr("O vídeo do stinger (%1) não foi encontrado. A transição foi feita com Fade.").arg(file));
    }
    return playable.spec;
}

void TransitionsController::setField(int index, const QString &field, const QVariant &value)
{
    edit(index, [&](TransitionSpec &button) { button = TransitionEdit::apply(button, field, value); });
}

void TransitionsController::setKind(int index, const QString &kind)
{
    setField(index, QStringLiteral("kind"), kind);
}

void TransitionsController::setDuration(int index, int durationMs)
{
    setField(index, QStringLiteral("durationMs"), durationMs);
}

void TransitionsController::setWipeDirection(int index, const QString &direction)
{
    setField(index, QStringLiteral("wipeDirection"), direction);
}

void TransitionsController::setStingerVideo(int index, const QString &path)
{
    setField(index, QStringLiteral("video"), path);
}

void TransitionsController::setStingerAudio(int index, const QString &path)
{
    setField(index, QStringLiteral("audio"), path);
}

void TransitionsController::setCutPoint(int index, int value)
{
    setField(index, QStringLiteral("cutPoint"), value);
}

void TransitionsController::setCutPointUnit(int index, const QString &unit)
{
    setField(index, QStringLiteral("cutPointUnit"), unit);
}

QVariantMap TransitionsController::describeOwn(const QVariantMap &transition) const
{
    const auto own = Transitions::optionalFromMap(transition);
    QVariantMap result = specForQml(own.value_or(m_buttons.front()));
    result.insert(QStringLiteral("isDefault"), !own.has_value());
    result.insert(QStringLiteral("name"), own ? Transitions::kindName(own->kind) : nameAt(0));
    return result;
}

QVariantMap TransitionsController::editOwn(const QVariantMap &transition, const QString &field,
                                           const QVariant &value) const
{
    const bool choosingKind = field == QLatin1String("kind");
    if (choosingKind && value.toString().isEmpty())
        return {}; // "Padrão": volta a usar o botão 1
    const auto own = Transitions::optionalFromMap(transition);
    if (own)
        return TransitionEdit::apply(*own, field, value).toMap();
    if (!choosingKind)
        return {};
    const auto kind = Transitions::kindFromName(value.toString());
    return kind ? startingPointFor(*kind).toMap() : QVariantMap{};
}

// Escolher um tipo para o input parte do primeiro botão desse tipo (vídeo do stinger, direção do
// Wipe); sem botão desse tipo, do botão 1 com o tipo trocado.
TransitionSpec TransitionsController::startingPointFor(TransitionKind kind) const
{
    if (const auto index = TransitionButtonList::indexOfKind(m_buttons, kind, 1))
        return m_buttons[std::size_t(*index)];
    return TransitionEdit::apply(m_buttons.front(), QStringLiteral("kind"), Transitions::kindName(kind));
}

QVariantList TransitionsController::buttonsForQml() const
{
    const QStringList buttonNames = names();
    QVariantList result;
    for (int index = 0; index < TransitionButtonCount; ++index)
        result.append(buttonForQml(index, buttonNames.at(index)));
    return result;
}

QVariantMap TransitionsController::buttonForQml(int index, const QString &name) const
{
    QVariantMap result = specForQml(m_buttons[std::size_t(index)]);
    result.insert(QStringLiteral("index"), index);
    result.insert(QStringLiteral("name"), name);
    return result;
}

QVariantMap TransitionsController::specForQml(const TransitionSpec &spec) const
{
    const StingerSettings &stinger = spec.stinger;
    const bool isStinger = spec.kind == TransitionKind::Stinger;
    return {
        {QStringLiteral("kind"), Transitions::kindName(spec.kind)},
        {QStringLiteral("durationMs"), spec.durationMs},
        {QStringLiteral("wipeDirection"), Transitions::directionName(spec.wipeDirection)},
        {QStringLiteral("videoPath"), stinger.videoPath},
        {QStringLiteral("videoName"), QFileInfo(stinger.videoPath).fileName()},
        {QStringLiteral("cutPointUnit"), Transitions::cutPointUnitName(stinger.cutPointUnit)},
        {QStringLiteral("cutPoint"), stinger.cutPoint},
        {QStringLiteral("audioPath"), stinger.audioPath},
        {QStringLiteral("audioName"), QFileInfo(stinger.audioPath).fileName()},
        {QStringLiteral("needsVideo"), isStinger && !stinger.hasVideo()},
        {QStringLiteral("videoMissing"), isStinger && stinger.hasVideo() && !m_exists(stinger.videoPath)},
        {QStringLiteral("audioMissing"), isStinger && !stinger.audioPath.isEmpty() && !m_exists(stinger.audioPath)},
    };
}

} // namespace fourclip
