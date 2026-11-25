#pragma once

#include <QString>

#include <optional>
#include <utility>

namespace fourclip::store {

// Resultado de uma leitura da loja: o valor ou o motivo legível (já traduzido) da falha.
template<typename T>
class StoreResult
{
public:
    static StoreResult success(T value) { return StoreResult(std::move(value), {}); }
    static StoreResult failure(const QString &reason) { return StoreResult(std::nullopt, reason); }

    bool ok() const { return m_value.has_value(); }
    const T &value() const { return *m_value; }
    T &value() { return *m_value; }
    const QString &error() const { return m_error; }

private:
    StoreResult(std::optional<T> value, QString error)
        : m_value(std::move(value)), m_error(std::move(error))
    {}

    std::optional<T> m_value;
    QString m_error;
};

} // namespace fourclip::store
