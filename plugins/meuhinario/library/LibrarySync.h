#pragma once

#include "ApiResult.h"
#include "LibraryTypes.h"

#include <QObject>
#include <QPointer>

#include <deque>
#include <functional>
#include <memory>

namespace fourclip::meuhinario {

class LibraryStore;
class MeuHinarioClient;

// Uma rodada de sincronização da biblioteca local com a conta, em passos sequenciais (um
// pedido em voo por vez, para não disputar a conexão durante o evento):
//
//   1. configurações de apresentação e as imagens de fundo que mudaram (updated_at) ou faltam;
//      a lista só é gravada depois das imagens, para uma falha no meio não marcar como em dia;
//   2. lista de hinários e o pacote de cada hinário offline (só grava se o checksum mudou);
//   3. hinos avulsos do cache que não estão num pacote offline (404 tira do cache).
//
// Qualquer falha de rede ou de servidor encerra a rodada com failed(); o que já foi gravado
// fica. 401 emite sessionExpired() e failed(). Só uma rodada por vez: start() durante uma
// rodada devolve false. cancel() larga a rodada em voo sem finished() nem failed(): as respostas
// que chegarem depois são ignoradas (ao sair da conta, nada pode regravar o cache). Quando
// sincronizar (ao entrar, a cada 15 min, nunca mudando o texto no ar) é decisão de quem chama.
class LibrarySync : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool running READ isRunning NOTIFY runningChanged)

public:
    LibrarySync(MeuHinarioClient *client, LibraryStore *store, QObject *parent = nullptr);

    Q_INVOKABLE bool start();
    void cancel();
    bool isRunning() const { return m_running; }

signals:
    void started();
    void progress(const QString &text);
    void finished();
    void failed(const QString &reason);
    void sessionExpired();
    void runningChanged();

private:
    using Step = std::function<void()>;

    void runNext();
    void insertNext(const QList<Step> &steps);
    void stop(ApiError error);
    void setRunning(bool running);
    // true quando o resultado permite seguir; false encerrou a rodada (ou ela já foi cancelada).
    bool proceed(ApiError error);

    void fetchSettings();
    void planImages(const QList<PresentationSetting> &fresh);
    bool needsImage(const PresentationSetting &fresh, const QList<PresentationSetting> &cached) const;
    void fetchImage(const PresentationSetting &setting);
    void fetchHymnals();
    void fetchPackage(const Hymnal &hymnal);
    void refreshLooseHymns();
    void refreshHymn(const Hymn &hymn);

    QPointer<MeuHinarioClient> m_client;
    LibraryStore *m_store = nullptr;
    // Contexto de todos os pedidos da rodada: destruído no cancel(), o transporte não entrega
    // as respostas que ainda estavam em voo.
    std::unique_ptr<QObject> m_round;
    std::deque<Step> m_steps;
    bool m_running = false;
};

} // namespace fourclip::meuhinario
