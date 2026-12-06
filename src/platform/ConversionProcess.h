#pragma once

#include "SlideConverter.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QProcessEnvironment>
#include <QString>
#include <QStringList>

#include <optional>

class QProcess;

namespace fourclip {

// Roda um programa externo de conversão e espera por ele, olhando o cancelamento e o
// tempo-limite do Job a cada instante; em qualquer dos dois, mata o processo.
//
// A entrada padrão do programa é fechada logo ao abrir: ninguém escreve nela, e o PowerShell
// com a entrada redirecionada e aberta pode ficar esperando por ela em vez de terminar.
//
// Andamento: cada linha "progress <feitos> <total>" na saída padrão vai para Job::progress e
// conta como sinal de vida. O tempo-limite conta desde a última linha (ou desde o início), então
// uma apresentação longa que avisa slide a slide não é cortada no meio.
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

    struct Progress
    {
        int done = 0;
        int total = 0;
        bool operator==(const Progress &) const = default;
    };

    static SlideConverter::Result run(const Command &command, const SlideConverter::Job &job);
    // O programa terminou sem erro mas o PDF não apareceu.
    static SlideConverter::Result missingPdf();
    // O programa terminou sem erro mas não gravou nenhuma imagem de slide.
    static SlideConverter::Result missingSlides();

    // Lê uma linha "progress 3 40" (com ou sem quebra de linha). Outras linhas, números
    // negativos ou feitos > total dão nullopt.
    static std::optional<Progress> parseProgress(const QByteArray &line);

private:
    static bool waitForExit(QProcess &process, const SlideConverter::Job &job);
    static bool readProgress(QProcess &process, const SlideConverter::Job &job);
    static SlideConverter::Result stop(QProcess &process, const SlideConverter::Job &job);
    static QString failure(const QByteArray &errorOutput, int exitCode);
};

} // namespace fourclip
