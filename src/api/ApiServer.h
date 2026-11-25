#pragma once

#include <QString>

class QTcpServer;

namespace fourclip {

// Resultado de abrir a porta de um servidor da API. Porta ocupada é comum (outro 4clip, o vMix,
// outro programa) e aparece no status, sem derrubar o app.
struct ListenOutcome
{
    // NoToken: nem tentou abrir, porque o cofre do sistema não deixou ler o token.
    enum class Kind { Listening, PortInUse, Failed, NoToken };

    Kind kind = Kind::Listening;
    QString detail; // mensagem do sistema quando Failed

    bool ok() const { return kind == Kind::Listening; }
};

// O que o ApiController liga e desliga: o servidor WebSocket e o HTTP.
class ApiServer
{
public:
    virtual ~ApiServer() = default;

    // Fecha o que estava aberto e ouve na porta (0: o sistema escolhe, para testes).
    virtual ListenOutcome listen(int port) = 0;
    virtual void close() = 0;
    virtual bool isListening() const = 0;
    virtual int port() const = 0;
};

// Ouve em todas as interfaces (a rede local da igreja). Porta 0: o sistema escolhe (testes).
ListenOutcome listenOnAnyAddress(QTcpServer *server, int port);

} // namespace fourclip
