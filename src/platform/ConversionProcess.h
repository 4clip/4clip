#pragma once

#include "SlideConverter.h"

#include <QCoreApplication>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

namespace fourclip {

// Roda um programa externo de conversão e espera por ele, olhando o cancelamento e o
// tempo-limite do Job a cada instante; em qualquer dos dois, mata o processo.
class ConversionProcess
{
    Q_DECLARE_TR_FUNCTIONS(ConversionProcess)

public:
    struct Command
    {
        QString program;
        QStringList arguments;
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    };

    static SlideConverter::Result run(const Command &command, const SlideConverter::Job &job);
    // O programa terminou sem erro mas o PDF não apareceu.
    static SlideConverter::Result missingPdf();

private:
    static QString failure(const QByteArray &errorOutput, int exitCode);
};

} // namespace fourclip
