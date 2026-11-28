#pragma once

#include "SlideConverter.h"

#include <QString>
#include <QStringList>

#include <functional>

namespace fourclip {

// Uma conversão de apresentação em PDF, tentando os conversores em ordem até um dar certo.
// Grava num arquivo provisório ao lado do destino e só renomeia no fim: um PDF pela metade
// (programa morto, cancelado) nunca parece pronto no cache.
struct SlideConversion
{
    enum class Outcome { Converted, NoConverter, Failed, Canceled };

    struct Result
    {
        Outcome outcome = Outcome::Failed;
        QStringList errors; // "Keynote: motivo", um por programa que tentou
    };

    QString source;
    QString pdf;
    std::chrono::milliseconds timeout {0};

    // `attempting` recebe o nome de cada programa antes de tentar (chamado nesta thread).
    Result run(const SlideConverters &converters, const std::atomic_bool &canceled,
        const std::function<void(const QString &)> &attempting) const;

private:
    bool publish(const QString &partial) const;
};

} // namespace fourclip
