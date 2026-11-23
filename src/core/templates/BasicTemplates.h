#pragma once

#include "ProjectTemplates.h"

namespace take {

// Modelos básicos: preset vazio, evento com 2 câmeras e transmissão simples.
namespace BasicTemplates {

ProjectTemplate emptyInfo();
Project empty();

ProjectTemplate twoCamerasInfo();
Project twoCameras();

ProjectTemplate simpleStreamInfo();
Project simpleStream();

} // namespace BasicTemplates
} // namespace take
