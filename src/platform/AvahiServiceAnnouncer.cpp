#include "AvahiServiceAnnouncer.h"

#include "Logging.h"

#include <QCoreApplication>

#include <avahi-client/client.h>
#include <avahi-client/publish.h>
#include <avahi-common/alternative.h>
#include <avahi-common/error.h>
#include <avahi-common/malloc.h>
#include <avahi-common/strlst.h>
#include <avahi-common/thread-watch.h>

#include <optional>
#include <string>

namespace fourclip {

namespace {

constexpr qsizetype MaxTxtEntryBytes = 255;

// Na ordem do anúncio (o Avahi acrescenta no começo da lista; daí o reverse).
AvahiStringList *txtOf(const ServiceAnnouncement &announcement)
{
    AvahiStringList *list = nullptr;
    for (const auto &[key, value] : announcement.txt) {
        const QByteArray entry = (key + '=' + value).left(MaxTxtEntryBytes);
        list = avahi_string_list_add_arbitrary(list, reinterpret_cast<const uint8_t *>(entry.constData()),
                                               size_t(entry.size()));
    }
    return avahi_string_list_reverse(list);
}

} // namespace

struct AvahiServiceAnnouncer::Link
{
    AvahiServiceAnnouncer *self = nullptr; // só lido e escrito na thread principal

    // Da thread do Avahi para a principal; o anunciante pode ter saído no meio do caminho.
    static void deliver(const std::weak_ptr<Link> &link, quint64 generation, const QString &registeredName)
    {
        QCoreApplication *app = QCoreApplication::instance();
        if (!app)
            return;
        QMetaObject::invokeMethod(
            app,
            [link, generation, registeredName] {
                const std::shared_ptr<Link> alive = link.lock();
                if (alive && alive->self)
                    alive->self->finished(generation, registeredName);
            },
            Qt::QueuedConnection);
    }
};

// Tudo aqui é lido e escrito na thread do Avahi ou com a trava do laço (avahi_threaded_poll_lock).
struct AvahiServiceAnnouncer::Shared
{
    std::weak_ptr<Link> link;
    AvahiThreadedPoll *poll = nullptr;
    bool pollRunning = false;
    AvahiClient *client = nullptr;
    AvahiEntryGroup *group = nullptr;
    std::optional<ServiceAnnouncement> wanted; // o que anunciar; nullopt depois de withdraw()
    std::string name;                          // o nome pedido, ou o alternativo depois de colisão
    quint64 generation = 0;

    void lock() { avahi_threaded_poll_lock(poll); }
    void unlock() { avahi_threaded_poll_unlock(poll); }

    // Com a trava. Solta o cliente que caiu (e o grupo junto) e cria um, se não há. O erro do
    // Avahi quando não conseguiu.
    int renewClient()
    {
        if (client && avahi_client_get_state(client) == AVAHI_CLIENT_FAILURE) {
            avahi_client_free(client);
            client = nullptr;
            group = nullptr;
        }
        int error = AVAHI_OK;
        if (!client)
            client = avahi_client_new(avahi_threaded_poll_get(poll), AVAHI_CLIENT_NO_FAIL, &Shared::clientChanged, this, &error);
        return error;
    }

    void lost()
    {
        wanted.reset();
        Link::deliver(link, generation, {});
    }

    // Monta e publica o grupo com o serviço pedido. false: o Avahi recusou.
    bool publish(AvahiClient *owner)
    {
        if (!wanted)
            return true;
        if (!group)
            group = avahi_entry_group_new(owner, &Shared::groupChanged, this);
        if (!group)
            return false;
        avahi_entry_group_reset(group);
        AvahiStringList *txt = txtOf(*wanted);
        int error = avahi_entry_group_add_service_strlst(
            group, AVAHI_IF_UNSPEC, AVAHI_PROTO_UNSPEC, AvahiPublishFlags(0), name.c_str(),
            wanted->type.toUtf8().constData(), nullptr, nullptr, uint16_t(wanted->port), txt);
        avahi_string_list_free(txt);
        if (error == AVAHI_ERR_COLLISION)
            return rename(owner);
        if (error == AVAHI_OK)
            error = avahi_entry_group_commit(group);
        if (error != AVAHI_OK)
            qCWarning(lcApi) << "Avahi recusou o anúncio:" << avahi_strerror(error);
        return error == AVAHI_OK;
    }

    // Nome já usado na rede: o Avahi sugere o próximo ("4clip #2") e o anúncio segue com ele.
    bool rename(AvahiClient *owner)
    {
        char *alternative = avahi_alternative_service_name(name.c_str());
        name = alternative;
        avahi_free(alternative);
        qCInfo(lcApi).noquote() << "Nome em uso na rede; anunciando como" << QString::fromStdString(name);
        return publish(owner);
    }

    static void groupChanged(AvahiEntryGroup *changed, AvahiEntryGroupState state, void *userdata)
    {
        auto *self = static_cast<Shared *>(userdata);
        if (state == AVAHI_ENTRY_GROUP_ESTABLISHED)
            Link::deliver(self->link, self->generation, QString::fromStdString(self->name));
        else if (state == AVAHI_ENTRY_GROUP_COLLISION && !self->rename(avahi_entry_group_get_client(changed)))
            self->lost();
        else if (state == AVAHI_ENTRY_GROUP_FAILURE)
            self->lost();
    }

    // O daemon subiu (RUNNING), está trocando o nome do host (COLLISION, REGISTERING: os
    // anúncios saem e voltam no RUNNING) ou caiu (FAILURE: o 4clip tenta de novo pelo
    // ServiceAnnouncer::LostHandler, com um cliente novo).
    static void clientChanged(AvahiClient *changed, AvahiClientState state, void *userdata)
    {
        auto *self = static_cast<Shared *>(userdata);
        if (state == AVAHI_CLIENT_S_RUNNING && !self->publish(changed))
            self->lost();
        else if ((state == AVAHI_CLIENT_S_COLLISION || state == AVAHI_CLIENT_S_REGISTERING) && self->group)
            avahi_entry_group_reset(self->group);
        else if (state == AVAHI_CLIENT_FAILURE && self->wanted) {
            qCWarning(lcApi) << "Avahi parou de responder:" << avahi_strerror(avahi_client_errno(changed));
            self->lost();
        }
    }
};

AvahiServiceAnnouncer::AvahiServiceAnnouncer()
    : m_link(std::make_shared<Link>())
    , m_shared(std::make_unique<Shared>())
{
    m_link->self = this;
    m_shared->link = m_link;
}

// Para o laço antes de soltar o cliente (que solta o grupo): nenhuma resposta fica no meio.
AvahiServiceAnnouncer::~AvahiServiceAnnouncer()
{
    m_link->self = nullptr;
    Shared &shared = *m_shared;
    if (!shared.poll)
        return;
    if (shared.pollRunning)
        avahi_threaded_poll_stop(shared.poll);
    if (shared.client)
        avahi_client_free(shared.client);
    avahi_threaded_poll_free(shared.poll);
}

bool AvahiServiceAnnouncer::announce(const ServiceAnnouncement &announcement)
{
    withdraw();
    if (!ensureClient())
        return false;
    Shared &shared = *m_shared;
    shared.lock();
    shared.wanted = announcement;
    shared.name = announcement.name.toUtf8().toStdString();
    shared.generation = ++m_generation;
    const bool running = avahi_client_get_state(shared.client) == AVAHI_CLIENT_S_RUNNING;
    const bool published = !running || shared.publish(shared.client); // sem daemon: publica quando ele subir
    if (!published)
        shared.wanted.reset();
    shared.unlock();
    m_announcing = published;
    if (published)
        qCInfo(lcApi) << "Anunciando" << announcement.type << "na porta" << announcement.port;
    return published;
}

void AvahiServiceAnnouncer::withdraw()
{
    const bool was = m_announcing;
    m_announcing = false;
    m_registeredName.clear();
    Shared &shared = *m_shared;
    if (!shared.poll)
        return;
    shared.lock();
    shared.wanted.reset();
    if (shared.group) {
        avahi_entry_group_free(shared.group); // tira o serviço da rede
        shared.group = nullptr;
    }
    shared.unlock();
    if (was)
        qCInfo(lcApi) << "Anúncio Avahi retirado";
}

// Laço e cliente na primeira vez; cliente novo se o anterior caiu (daemon reiniciou).
bool AvahiServiceAnnouncer::ensureClient()
{
    Shared &shared = *m_shared;
    if (!shared.poll)
        shared.poll = avahi_threaded_poll_new();
    if (!shared.poll)
        return false;
    shared.lock();
    const int error = shared.renewClient();
    shared.unlock();
    if (!shared.client) {
        qCWarning(lcApi) << "Avahi indisponível:" << avahi_strerror(error);
        return false;
    }
    if (!shared.pollRunning)
        shared.pollRunning = avahi_threaded_poll_start(shared.poll) >= 0;
    return shared.pollRunning;
}

void AvahiServiceAnnouncer::finished(quint64 generation, const QString &registeredName)
{
    if (!m_announcing || generation != m_generation)
        return; // resposta de um anúncio que já saiu
    if (!registeredName.isEmpty()) {
        m_registeredName = registeredName;
        qCInfo(lcApi).noquote() << "Anunciado na rede como" << m_registeredName;
        notifyConfirmed();
        return;
    }
    m_announcing = false;
    m_registeredName.clear();
    notifyLost();
}

} // namespace fourclip
