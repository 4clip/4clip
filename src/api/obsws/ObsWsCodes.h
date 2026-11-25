#pragma once

#include <QLatin1StringView>

namespace fourclip::ObsWs {

// Números do protocolo obs-websocket 5.x, com os valores da especificação oficial (só os que o
// 4clip usa). Clientes como o Companion, o Touch Portal e o Streamer.bot comparam com eles.

inline constexpr int RpcVersion = 1;
inline constexpr int DefaultPort = 4455;
// A versão do protocolo que o 4clip imita.
inline constexpr QLatin1StringView ObsWebSocketVersion("5.5.0");
// O que GetVersion diz em obsVersion: o nível de compatibilidade que os clientes conferem, não um
// OBS de verdade (a versão do 4clip vai em fourclipVersion).
inline constexpr QLatin1StringView ObsCompatVersion("30.2.0");

enum class OpCode {
    Hello = 0,
    Identify = 1,
    Identified = 2,
    Reidentify = 3,
    Event = 5,
    Request = 6,
    RequestResponse = 7,
    RequestBatch = 8,
    RequestBatchResponse = 9,
};

enum class CloseCode {
    UnknownReason = 4000,
    MessageDecodeError = 4002,
    MissingDataField = 4003,
    InvalidDataFieldType = 4004,
    InvalidDataFieldValue = 4005,
    UnknownOpCode = 4006,
    NotIdentified = 4007,
    AlreadyIdentified = 4008,
    AuthenticationFailed = 4009,
    UnsupportedRpcVersion = 4010,
    SessionInvalidated = 4011,
    UnsupportedFeature = 4012,
};

enum class RequestStatus {
    Success = 100,
    MissingRequestType = 203,
    UnknownRequestType = 204,
    GenericError = 205,
    UnsupportedRequestBatchExecutionType = 206,
    NotReady = 207,
    MissingRequestField = 300,
    MissingRequestData = 301,
    InvalidRequestField = 400,
    InvalidRequestFieldType = 401,
    RequestFieldOutOfRange = 402,
    RequestFieldEmpty = 403,
    TooManyRequestFields = 404,
    OutputRunning = 500,
    OutputNotRunning = 501,
    StudioModeActive = 505,
    ResourceNotFound = 600,
    InvalidResourceState = 604,
    RequestProcessingFailed = 702,
    CannotAct = 703,
};

// Bits de eventSubscriptions (e o eventIntent de cada evento).
namespace EventSubscription {
inline constexpr int None = 0;
inline constexpr int General = 1 << 0;
inline constexpr int Config = 1 << 1;
inline constexpr int Scenes = 1 << 2;
inline constexpr int Inputs = 1 << 3;
inline constexpr int Transitions = 1 << 4;
inline constexpr int Filters = 1 << 5;
inline constexpr int Outputs = 1 << 6;
inline constexpr int SceneItems = 1 << 7;
inline constexpr int MediaInputs = 1 << 8;
inline constexpr int Vendors = 1 << 9;
inline constexpr int Ui = 1 << 10;
// Sem os de alto volume (1 << 16 a 1 << 19), como no OBS. É o padrão de um Identify sem o campo.
inline constexpr int All = 0x7FF;
} // namespace EventSubscription

enum class BatchExecution {
    None = -1,
    SerialRealtime = 0,
    SerialFrame = 1,
    Parallel = 2,
};

} // namespace fourclip::ObsWs
