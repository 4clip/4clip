#include "LibrarySync.h"

#include "LibraryLogging.h"
#include "LibraryStore.h"
#include "MeuHinarioClient.h"

#include <QCoreApplication>

#include <algorithm>

namespace fourclip::meuhinario {

LibrarySync::LibrarySync(MeuHinarioClient *client, LibraryStore *store, QObject *parent)
    : QObject(parent)
    , m_client(client)
    , m_store(store)
{
    Q_ASSERT(m_store);
}

bool LibrarySync::start()
{
    if (m_running || !m_client)
        return false;
    m_steps = {[this] { fetchSettings(); }, [this] { fetchHymnals(); }, [this] { refreshLooseHymns(); }};
    m_round = std::make_unique<QObject>();
    setRunning(true);
    emit started();
    runNext();
    return true;
}

void LibrarySync::cancel()
{
    if (!m_running)
        return;
    m_steps.clear();
    m_round.reset();
    setRunning(false);
    qCDebug(lcMeuHinario) << "sincronização cancelada";
}

void LibrarySync::runNext()
{
    if (m_steps.empty()) {
        setRunning(false);
        emit finished();
        return;
    }
    const Step step = std::move(m_steps.front());
    m_steps.pop_front();
    step();
}

void LibrarySync::insertNext(const QList<Step> &steps)
{
    m_steps.insert(m_steps.begin(), steps.cbegin(), steps.cend());
}

bool LibrarySync::proceed(ApiError error)
{
    // Cancelada durante esta mesma resposta (o 401 do client já fez a conta sair): ignora.
    if (!m_running)
        return false;
    if (error == ApiError::None)
        return true;
    stop(error);
    return false;
}

void LibrarySync::stop(ApiError error)
{
    m_steps.clear();
    setRunning(false);
    if (error == ApiError::SessionExpired)
        emit sessionExpired();
    qCWarning(lcMeuHinario) << "sincronização interrompida:" << int(error);
    emit failed(errorText(error));
}

void LibrarySync::setRunning(bool running)
{
    if (m_running == running)
        return;
    m_running = running;
    emit runningChanged();
}

void LibrarySync::fetchSettings()
{
    emit progress(QCoreApplication::translate("MeuHinario", "Baixando configurações de apresentação"));
    m_client->presentationSettings(m_round.get(), [this](const ApiResult<QList<PresentationSetting>> &result) {
        if (proceed(result.error))
            planImages(result.value);
    });
}

void LibrarySync::planImages(const QList<PresentationSetting> &fresh)
{
    const QList<PresentationSetting> cached = m_store->settings();
    QList<Step> steps;
    for (const PresentationSetting &setting : fresh) {
        if (needsImage(setting, cached))
            steps.append([this, setting] { fetchImage(setting); });
    }
    steps.append([this, fresh] {
        m_store->saveSettings(fresh);
        runNext();
    });
    insertNext(steps);
    runNext();
}

bool LibrarySync::needsImage(const PresentationSetting &fresh, const QList<PresentationSetting> &cached) const
{
    if (!fresh.hasBackgroundImage || fresh.removed)
        return false;
    const auto old = std::find_if(cached.cbegin(), cached.cend(),
        [&fresh](const PresentationSetting &s) { return s.id == fresh.id; });
    const bool unchanged = old != cached.cend() && old->updatedAt == fresh.updatedAt;
    return !unchanged || m_store->imageFile(fresh.id).isEmpty();
}

void LibrarySync::fetchImage(const PresentationSetting &setting)
{
    emit progress(QCoreApplication::translate("MeuHinario", "Baixando o fundo de “%1”").arg(setting.name));
    m_client->settingImage(setting.id, m_round.get(), [this, id = setting.id](const ApiResult<BackgroundImage> &result) {
        // Sem imagem no servidor (404) ou imagem inválida: segue sem fundo e tenta na próxima.
        const bool missing = result.error == ApiError::NotFound || result.error == ApiError::InvalidResponse;
        if (!missing && !proceed(result.error))
            return;
        if (result.ok())
            m_store->saveImage(id, result.value);
        runNext();
    });
}

void LibrarySync::fetchHymnals()
{
    emit progress(QCoreApplication::translate("MeuHinario", "Atualizando a lista de hinários"));
    m_client->hymnals(m_round.get(), [this](const ApiResult<QList<Hymnal>> &result) {
        if (!proceed(result.error))
            return;
        m_store->saveHymnals(result.value);
        QList<Step> steps;
        for (const Hymnal &hymnal : result.value) {
            if (m_store->isOffline(hymnal.id))
                steps.append([this, hymnal] { fetchPackage(hymnal); });
        }
        insertNext(steps);
        runNext();
    });
}

void LibrarySync::fetchPackage(const Hymnal &hymnal)
{
    emit progress(QCoreApplication::translate("MeuHinario", "Baixando o hinário “%1”").arg(hymnal.name));
    const QString known = m_store->package(hymnal.id).value_or(HymnalPackage()).checksum;
    m_client->hymnalPackage(hymnal.id, known, m_round.get(),
        [this, id = hymnal.id, known](const ApiResult<std::optional<HymnalPackage>> &result) {
            if (result.error == ApiError::NotFound)
                m_store->setOffline(id, false);
            else if (!proceed(result.error))
                return;
            if (result.ok() && result.value && result.value->checksum != known)
                m_store->savePackage(*result.value);
            runNext();
        });
}

void LibrarySync::refreshLooseHymns()
{
    const QList<int> offline = m_store->offlineHymnalIds();
    QList<Step> steps;
    for (const Hymn &hymn : m_store->looseHymns()) {
        if (!offline.contains(hymn.hymnalId))
            steps.append([this, hymn] { refreshHymn(hymn); });
    }
    if (!steps.isEmpty())
        emit progress(QCoreApplication::translate("MeuHinario", "Atualizando os hinos salvos"));
    insertNext(steps);
    runNext();
}

void LibrarySync::refreshHymn(const Hymn &hymn)
{
    m_client->hymn(hymn.id, m_round.get(), [this, id = hymn.id](const ApiResult<Hymn> &result) {
        if (result.error == ApiError::NotFound)
            m_store->removeHymn(id);
        else if (!proceed(result.error))
            return;
        if (result.ok())
            m_store->upsertHymn(result.value);
        runNext();
    });
}

} // namespace fourclip::meuhinario
