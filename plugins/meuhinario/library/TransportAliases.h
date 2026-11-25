#pragma once

#include "ApiTransport.h"
#include "JsonFile.h"
#include "NetworkTransport.h"

// Transporte HTTP e arquivo JSON moram em plugins/common (fourclipplugin_common). Estes nomes deixam
// o código do Meu Hinário igual ao de antes da extração.
namespace fourclip::meuhinario {

using plugincommon::ApiRequest;
using plugincommon::ApiResponse;
using plugincommon::ApiTransport;
using plugincommon::HttpMethod;
using plugincommon::JsonFile;
using plugincommon::NetworkTransport;
using plugincommon::routeOf;
using plugincommon::TransportCallback;

} // namespace fourclip::meuhinario
