#pragma once

#include "StoreTypes.h"

#include <QUrl>

namespace fourclip::store {

// Endereços da API da loja a partir do endereço base configurado, e a regra de quais
// endereços o 4clip aceita pedir: https para qualquer host; http só para a própria máquina
// (127.0.0.1, localhost, ::1), para desenvolvimento e testes. Vale para a loja, os pacotes,
// os redirecionamentos e as imagens.
class StoreEndpoints
{
public:
    explicit StoreEndpoints(QUrl base = {});

    bool isConfigured() const;
    const QUrl &base() const { return m_base; }

    QUrl catalog(const StoreQuery &query) const;
    QUrl details(const QString &pluginId, const StoreQuery &query) const;
    // Resolve uma url da loja (relativa ao endereço base ou absoluta). Vazia se não for permitida.
    QUrl resolve(const QUrl &url) const;

    static bool isAllowed(const QUrl &url);

private:
    QUrl api(const QString &path, const StoreQuery &query) const;

    QUrl m_base;
};

} // namespace fourclip::store
