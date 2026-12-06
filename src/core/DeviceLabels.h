#pragma once

#include <QStringList>

namespace fourclip::DeviceLabels {

// Nomes que o operador consegue distinguir numa lista de aparelhos, na mesma ordem. Dois
// aparelhos do mesmo modelo têm o mesmo nome no sistema (duas placas HDMI→USB aparecem como
// "USB Video"): o primeiro fica como está e os seguintes ganham número, "USB Video (2)",
// "USB Video (3)". O número pula um nome que já existe na lista. Só o texto mostrado muda: o id
// do aparelho (o que o preset grava) é outro campo e não passa por aqui. Traduzido na hora.
QStringList distinct(const QStringList &names);

} // namespace fourclip::DeviceLabels
