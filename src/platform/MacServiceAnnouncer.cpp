#include "MacServiceAnnouncer.h"

#include "Logging.h"

#include <QtEndian>

namespace fourclip {

MacServiceAnnouncer::~MacServiceAnnouncer()
{
    withdraw();
}

bool MacServiceAnnouncer::announce(const ServiceAnnouncement &announcement)
{
    withdraw();
    const QByteArray txt = announcement.txtRecord();
    DNSServiceRef ref = nullptr;
    const DNSServiceErrorType error = DNSServiceRegister(
        &ref, 0, kDNSServiceInterfaceIndexAny, announcement.name.toUtf8().constData(),
        announcement.type.toUtf8().constData(), nullptr, nullptr, qToBigEndian(quint16(announcement.port)),
        quint16(txt.size()), txt.constData(), &MacServiceAnnouncer::registered, this);
    if (error != kDNSServiceErr_NoError) {
        qCWarning(lcApi) << "Bonjour recusou o anúncio" << announcement.type << "erro" << error;
        return false;
    }
    m_ref = ref;
    m_notifier = std::make_unique<QSocketNotifier>(DNSServiceRefSockFD(ref), QSocketNotifier::Read);
    QObject::connect(m_notifier.get(), &QSocketNotifier::activated, m_notifier.get(), [this] { processReply(); });
    qCInfo(lcApi) << "Anunciando" << announcement.type << "na porta" << announcement.port;
    return true;
}

// O notificador para antes do registro (o socket dele morre com o DNSServiceRefDeallocate) e sai
// depois, pelo laço: withdraw() pode vir de dentro do próprio sinal dele (processReply).
void MacServiceAnnouncer::withdraw()
{
    if (!m_ref)
        return;
    m_notifier->setEnabled(false);
    m_notifier.release()->deleteLater();
    DNSServiceRefDeallocate(m_ref);
    m_ref = nullptr;
    m_registeredName.clear();
    qCInfo(lcApi) << "Anúncio Bonjour retirado";
}

void MacServiceAnnouncer::processReply()
{
    if (m_ref && DNSServiceProcessResult(m_ref) != kDNSServiceErr_NoError) {
        qCWarning(lcApi) << "Bonjour parou de responder; anúncio retirado";
        withdraw();
        notifyLost();
    }
}

void DNSSD_API MacServiceAnnouncer::registered(DNSServiceRef, DNSServiceFlags, DNSServiceErrorType error,
                                                const char *name, const char *, const char *, void *context)
{
    auto *self = static_cast<MacServiceAnnouncer *>(context);
    if (error != kDNSServiceErr_NoError) {
        qCWarning(lcApi) << "Bonjour não registrou o anúncio, erro" << error;
        self->withdraw(); // a norma permite liberar o registro dentro da própria resposta
        self->notifyLost();
        return;
    }
    self->m_registeredName = QString::fromUtf8(name);
    qCInfo(lcApi).noquote() << "Anunciado na rede como" << self->m_registeredName;
    self->notifyConfirmed();
}

} // namespace fourclip
