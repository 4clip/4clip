// DnsServiceRegister e companhia só aparecem no windns.h com o alvo Windows 10 ou mais novo.
#if !defined(_WIN32_WINNT) || _WIN32_WINNT < 0x0A00
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#include <windows.h>
#include <windns.h>

#include "WindowsServiceAnnouncer.h"

#include "Logging.h"

#include <QCoreApplication>
#include <QHostInfo>

#include <atomic>
#include <utility>
#include <string>
#include <vector>

namespace fourclip {

namespace {

// Onde o pedido está. A resposta do Windows (outra thread) e a thread principal disputam a
// mudança de etapa por compare_exchange: quem muda decide quem apaga o pedido.
enum class Stage {
    Registering, // esperando a resposta do registro
    Registered,  // anunciado; a thread principal é a dona
    Failed,      // o Windows recusou; a thread principal apaga
    Cancelling,  // retirado antes da resposta: a resposta do cancelamento apaga
    Withdrawing, // retirada pedida: a resposta da retirada apaga
};

std::wstring wide(const QString &text)
{
    return text.toStdWString();
}

// O Windows recebe o nome inteiro ("instância.tipo.local"): ponto e barra invertida da instância
// são escapados como o DNS-SD pede ("N. Sra." vira "N\. Sra\."), senão viram outro rótulo.
QString escapedInstance(QString name)
{
    name.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    name.replace(QLatin1Char('.'), QStringLiteral("\\."));
    return name;
}

// Nome completo da instância ("4clip do Pedro._fourclip._tcp.local"), o host (".local") e o TXT. Sem
// endereços: o Windows responde com os do próprio host. nullptr se o Windows recusou.
PDNS_SERVICE_INSTANCE instanceOf(const ServiceAnnouncement &announcement)
{
    const std::wstring instanceName = wide(escapedInstance(announcement.name) + QLatin1Char('.') + announcement.type + QStringLiteral(".local"));
    const std::wstring hostName = wide(QHostInfo::localHostName() + QStringLiteral(".local"));
    std::vector<std::wstring> keys;
    std::vector<std::wstring> values;
    for (const auto &[key, value] : announcement.txt) {
        keys.push_back(wide(QString::fromUtf8(key)));
        values.push_back(wide(QString::fromUtf8(value)));
    }
    std::vector<PCWSTR> keyPointers;
    std::vector<PCWSTR> valuePointers;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        keyPointers.push_back(keys[i].c_str());
        valuePointers.push_back(values[i].c_str());
    }
    return DnsServiceConstructInstance(instanceName.c_str(), hostName.c_str(), nullptr, nullptr, WORD(announcement.port), 0,
                                       0, DWORD(keys.size()), keyPointers.empty() ? nullptr : keyPointers.data(),
                                       valuePointers.empty() ? nullptr : valuePointers.data());
}

} // namespace

struct WindowsServiceAnnouncer::Link
{
    WindowsServiceAnnouncer *self = nullptr; // só lido e escrito na thread principal

    // Da thread do Windows para a principal; o anunciante pode ter saído no meio do caminho.
    static void deliver(const std::weak_ptr<Link> &link, quint64 generation, bool registered, const QString &name)
    {
        QCoreApplication *app = QCoreApplication::instance();
        if (!app)
            return;
        QMetaObject::invokeMethod(
            app,
            [link, generation, registered, name] {
                const std::shared_ptr<Link> alive = link.lock();
                if (alive && alive->self)
                    alive->self->finished(generation, registered, name);
            },
            Qt::QueuedConnection);
    }
};

struct WindowsServiceAnnouncer::Registration
{
    std::weak_ptr<Link> link;
    quint64 generation = 0;
    PDNS_SERVICE_INSTANCE instance = nullptr;
    DNS_SERVICE_REGISTER_REQUEST request{};
    DNS_SERVICE_CANCEL cancel{};
    std::atomic<Stage> stage{Stage::Registering};

    ~Registration()
    {
        if (instance)
            DnsServiceFreeInstance(instance);
    }

    // Pede o registro; DNS_REQUEST_PENDING se aceito (a resposta vem por completed()).
    DWORD start()
    {
        request.Version = DNS_QUERY_REQUEST_VERSION1;
        request.InterfaceIndex = 0; // todas as interfaces
        request.pServiceInstance = instance;
        request.pRegisterCompletionCallback = &Registration::completed;
        request.pQueryContext = this;
        request.hCredentials = nullptr;
        request.unicastEnabled = FALSE;
        return DnsServiceRegister(&request, &cancel);
    }

    // Numa thread do Windows: resposta do registro, do cancelamento ou da retirada. Depois que
    // a etapa sai de Registering, a thread principal pode apagar o pedido (Failed) ou retirá-lo
    // (Registered, e a resposta da retirada apaga): por isso link e generation são copiados antes.
    static VOID WINAPI completed(DWORD status, PVOID context, PDNS_SERVICE_INSTANCE answered)
    {
        auto *self = static_cast<Registration *>(context);
        const std::weak_ptr<Link> link = self->link;
        const quint64 generation = self->generation;
        const QString name = answered && answered->pszInstanceName ? QString::fromWCharArray(answered->pszInstanceName)
                                                                   : QString();
        if (answered && answered != self->instance)
            DnsServiceFreeInstance(answered);
        Stage expected = Stage::Registering;
        const Stage next = status == ERROR_SUCCESS ? Stage::Registered : Stage::Failed;
        if (self->stage.compare_exchange_strong(expected, next)) {
            Link::deliver(link, generation, next == Stage::Registered, name); // não toca mais em self
            return;
        }
        // O cancelamento chegou tarde e o registro valeu: tira da rede antes de apagar.
        if (expected == Stage::Cancelling && status == ERROR_SUCCESS) {
            self->stage = Stage::Withdrawing;
            if (DnsServiceDeRegister(&self->request, nullptr) == DNS_REQUEST_PENDING)
                return;
        }
        delete self;
    }
};

WindowsServiceAnnouncer::WindowsServiceAnnouncer()
    : m_link(std::make_shared<Link>())
{
    m_link->self = this;
}

WindowsServiceAnnouncer::~WindowsServiceAnnouncer()
{
    withdraw();
    m_link->self = nullptr;
}

bool WindowsServiceAnnouncer::announce(const ServiceAnnouncement &announcement)
{
    withdraw();
    auto registration = std::make_unique<Registration>();
    registration->link = m_link;
    registration->generation = ++m_generation;
    registration->instance = instanceOf(announcement);
    if (!registration->instance) {
        qCWarning(lcApi) << "Windows não montou o anúncio" << announcement.type;
        return false;
    }
    const DWORD status = registration->start();
    if (status != DNS_REQUEST_PENDING) {
        qCWarning(lcApi) << "Windows recusou o anúncio" << announcement.type << "erro" << status;
        return false;
    }
    m_registration = registration.release();
    qCInfo(lcApi) << "Anunciando" << announcement.type << "na porta" << announcement.port;
    return true;
}

void WindowsServiceAnnouncer::withdraw()
{
    Registration *registration = std::exchange(m_registration, nullptr);
    if (!registration)
        return;
    m_registeredName.clear();
    Stage expected = Stage::Registering;
    if (registration->stage.compare_exchange_strong(expected, Stage::Cancelling)) {
        // A resposta (cancelado, ou registrado e então retirado) apaga o pedido.
        DnsServiceRegisterCancel(&registration->cancel);
        return;
    }
    if (expected == Stage::Registered) {
        registration->stage = Stage::Withdrawing;
        if (DnsServiceDeRegister(&registration->request, nullptr) == DNS_REQUEST_PENDING) {
            qCInfo(lcApi) << "Anúncio mDNS retirado";
            return;
        }
    }
    delete registration; // Failed, ou a retirada foi recusada na hora: não vem mais resposta
}

void WindowsServiceAnnouncer::finished(quint64 generation, bool registered, const QString &name)
{
    if (!m_registration || generation != m_registration->generation)
        return; // resposta de um anúncio que já saiu
    if (registered) {
        m_registeredName = name;
        qCInfo(lcApi).noquote() << "Anunciado na rede como" << m_registeredName;
        notifyConfirmed();
        return;
    }
    qCWarning(lcApi) << "Windows não registrou o anúncio";
    delete std::exchange(m_registration, nullptr); // Failed: nenhuma resposta mais virá
    m_registeredName.clear();
    notifyLost();
}

} // namespace fourclip
