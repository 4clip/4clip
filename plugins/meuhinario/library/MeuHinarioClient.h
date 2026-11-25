#pragma once

#include "ApiResult.h"
#include "TransportAliases.h"
#include "LibraryTypes.h"

#include <QObject>
#include <QPointer>

#include <optional>

namespace fourclip::meuhinario {

// Chamadas tipadas à API do Meu Hinário (/api/v1). Cada método é assíncrono e responde por
// callback, uma vez, com ApiResult<T>. Escolhemos callback em vez de sinal porque cada resposta
// pertence a um pedido (vários podem estar em voo), e o chamador não precisa casar sinais com
// pedidos. O `context` funciona como no QObject::connect: destruído antes da resposta, o
// callback não é chamado.
//
// Toda resposta 401 vira ApiError::SessionExpired e também emite sessionExpired(), para que a
// conta trate a sessão num lugar só, qualquer que tenha sido a chamada.
//
// O transporte não pertence ao client e precisa viver mais que ele.
class MeuHinarioClient : public QObject
{
    Q_OBJECT

public:
    explicit MeuHinarioClient(ApiTransport *transport, QObject *parent = nullptr);

    void setToken(const QString &token);
    bool hasToken() const { return !m_token.isEmpty(); }

    // Login por código (sem token).
    void requestDeviceCode(const QString &deviceName, const QObject *context, ApiCallback<DeviceCode> done);
    void pollDeviceToken(const QString &deviceCode, const QObject *context, ApiCallback<DevicePoll> done);
    // Revoga o token no servidor e o esquece aqui, mesmo se o servidor não responder.
    void logout(const QObject *context, ApiCallback<NoContent> done);

    void hymnals(const QObject *context, ApiCallback<QList<Hymnal>> done);
    void hymns(const HymnQuery &query, const QObject *context, ApiCallback<HymnPage> done);
    void hymn(int hymnId, const QObject *context, ApiCallback<Hymn> done);
    // Com `knownChecksum`, pede só se mudou (If-None-Match); 304 responde std::nullopt.
    void hymnalPackage(int hymnalId, const QString &knownChecksum, const QObject *context,
        ApiCallback<std::optional<HymnalPackage>> done);

    void presentationSettings(const QObject *context, ApiCallback<QList<PresentationSetting>> done);
    void settingImage(int settingId, const QObject *context, ApiCallback<BackgroundImage> done);

signals:
    void sessionExpired();

private:
    template<typename T>
    using Parser = std::function<std::optional<T>(const ApiResponse &)>;

    template<typename T>
    void call(const ApiRequest &request, const QObject *context, Parser<T> parse, ApiCallback<T> done);
    ApiRequest authorized(HttpMethod method, const QString &path) const;
    void reportSession(ApiError error);

    ApiTransport *m_transport = nullptr;
    QString m_token;
};

} // namespace fourclip::meuhinario
