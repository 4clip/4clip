#pragma once

#include "ObsWsRequests.h"

#include <QCoreApplication>

namespace fourclip {

class ApiFunctions;
class OutputController;

// Transmissão e gravação do program. Ligar e desligar vão pelas funções da API
// (StartStreaming...), com as mesmas recusas; o status só traz o que o 4clip sabe de verdade
// (nada de bytes ou reconexão inventados).
class ObsWsOutputRequests
{
    Q_DECLARE_TR_FUNCTIONS(ObsWsOutputRequests)

public:
    ObsWsOutputRequests(ApiFunctions *functions, OutputController *output);

    void registerIn(ObsWsRequests &table);

private:
    // Uma saída do ponto de vista do obs-websocket.
    struct Output
    {
        QString startFunction; // do ApiFunctions
        QString stopFunction;
        bool (OutputController::*active)() const = nullptr;
        int (OutputController::*seconds)() const = nullptr;
    };

    void addOutput(ObsWsRequests &table, const QString &suffix, const Output &output);
    ObsWsResult start(const Output &output, const ObsWsCall &call);
    ObsWsResult stop(const Output &output, const ObsWsCall &call);
    ObsWsResult toggle(const Output &output, const ObsWsCall &call);
    ObsWsResult status(const Output &output) const;
    bool isActive(const Output &output) const;
    // StopRecord: o arquivo, quando o 4clip sabe qual é.
    QJsonObject recordingPath() const;

    ApiFunctions *m_functions = nullptr;
    OutputController *m_output = nullptr;
    Output m_stream;
    Output m_record;
};

} // namespace fourclip
