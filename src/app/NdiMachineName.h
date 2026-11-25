#pragma once

#include <QString>

namespace fourclip::NdiMachineName {

// Como o NDI costuma chamar este computador: o nome de rede sem o domínio, em maiúsculas
// ("ESTUDIO"). É uma estimativa (o NDI pode usar outro nome). Lido do sistema aqui, na raiz de
// composição, e passado pelo construtor a quem mostra ou compara o nome (Saídas externas e a
// procura de fontes NDI), para os dois usarem o mesmo e os testes passarem um fixo.
QString thisComputer();

} // namespace fourclip::NdiMachineName
