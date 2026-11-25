#include "PluginDraftFeed.h"

#include "DraftPreview.h"

#include <QPointer>

namespace fourclip {

PluginDraftFeed::PluginDraftFeed(QObject *parent)
    : QObject(parent)
{
}

void PluginDraftFeed::setDrafts(PluginDrafts *drafts)
{
    if (drafts == m_drafts)
        return;
    cancel();
    m_drafts = drafts;
}

bool PluginDraftFeed::draws(const Input &draft) const
{
    return draft.kind != InputKind::Plugin || (m_drafts && m_drafts->drawsDraft(draft));
}

bool PluginDraftFeed::follows(const Input &draft) const
{
    return m_requested && DraftPreview::sameSource(*m_requested, draft);
}

bool PluginDraftFeed::request(const Input &draft)
{
    cancel();
    if (!m_drafts)
        return false;
    m_requested = draft; // o quadro pode chegar já dentro de showDraft
    const QPointer<PluginDraftFeed> self(this);
    PluginDrafts::Listener listener;
    listener.frame = [self](const QString &imageFile) {
        if (self)
            emit self->frameReady(imageFile);
    };
    listener.ended = [self] {
        if (!self)
            return;
        self->m_requested.reset();
        emit self->ended();
    };
    if (m_drafts->showDraft(draft, std::move(listener)))
        return true;
    m_requested.reset();
    return false;
}

void PluginDraftFeed::cancel()
{
    if (!m_requested)
        return;
    m_requested.reset();
    if (m_drafts)
        m_drafts->clearDraft();
}

} // namespace fourclip
