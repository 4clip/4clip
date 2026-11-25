#pragma once

#include <QString>

namespace fourclip::MediaTime {

// Tempo de mídia para a tela: "0:07", "12:34", "1:02:03". Negativo vira "0:00".
QString format(int ms);

} // namespace fourclip::MediaTime
