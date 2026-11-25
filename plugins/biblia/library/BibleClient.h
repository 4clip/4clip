#pragma once

#include "ApiTransport.h"
#include "BibleError.h"
#include "BibleTypes.h"
#include "DownloadedPackage.h"

#include <QList>
#include <QObject>
#include <QString>

#include <optional>

namespace fourclip::biblia {

// As duas chamadas que o plugin Bíblia faz ao Meu Hinário, sem conta: a lista de versões
// (GET /api/v1/bible/versions) e o pacote de uma versão (GET /api/v1/bible/versions/{id}/package).
// Livros, capítulos, faixas e busca são locais, no pacote baixado.
//
// O pacote só é aceito se o sha256 do corpo for igual ao X-Content-SHA256 (sem o cabeçalho, é
// recusado), se tiver até MaxPackageBytes, se passar no PackageReader e se for da versão pedida.
// Com `knownChecksum`, pede só se mudou (If-None-Match); 304 responde std::nullopt.
//
// Responde por callback, uma vez, como o MeuHinarioClient: `context` destruído antes da
// resposta, o callback não é chamado. O transporte não pertence ao client e vive mais que ele.
class BibleClient : public QObject
{
    Q_OBJECT

public:
    static constexpr qsizetype MaxPackageBytes = qsizetype(30) * 1024 * 1024;

    explicit BibleClient(plugincommon::ApiTransport *transport, QObject *parent = nullptr);

    void versions(const QObject *context, BibleCallback<QList<VersionInfo>> done);
    void package(const QString &id, const QString &knownChecksum, const QObject *context,
        BibleCallback<std::optional<DownloadedPackage>> done);

    // [a-z0-9-]{1,64}, a regra do servidor. Outro id nem vai à rede.
    static bool isValidId(const QString &id);

private:
    plugincommon::ApiTransport *m_transport = nullptr;
};

} // namespace fourclip::biblia
