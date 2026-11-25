#pragma once

#include "LinkRelay.h"
#include "OpenUrlEventFilter.h"

#include <QObject>
#include <QStringList>

#include <utility>

class QCoreApplication;

namespace fourclip {

// Todos os caminhos por onde um link `fourclip://` chega a este processo, num lugar só: o evento
// do macOS (OpenUrlEventFilter), o argumento do processo e outro processo (LinkRelay, Windows e
// Linux). Também registra o esquema onde isso é feito ao iniciar (UrlSchemeRegistration).
// Os links esperam até a interface existir (setHandler).
class IncomingLinks : public QObject
{
    Q_OBJECT

public:
    explicit IncomingLinks(QCoreApplication *application, QObject *parent = nullptr);

    // true se os argumentos trazem um link e um 4clip já aberto o recebeu: este processo pode
    // sair sem criar motor nem janela.
    static bool handedOver(const QStringList &arguments);

    void setHandler(OpenUrlEventFilter::Handler handler) { m_inbox.setHandler(std::move(handler)); }

private:
    OpenUrlEventFilter m_inbox;
    LinkRelay m_relay;
};

} // namespace fourclip
