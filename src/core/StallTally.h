#pragma once

#include <QtGlobal>

#include <optional>

namespace fourclip {

// Atrasos de um relógio da thread da interface, somados até o próximo relatório: a maior travada
// e quantas passaram do limite. Sem travada no período, não há relatório (o log fica limpo).
class StallTally
{
public:
    // A partir daqui a interface "parou" para o operador (clique sem resposta, vídeo do cartão parado).
    static constexpr qint64 StallMs = 100;

    struct Report
    {
        qint64 longestMs = 0;
        int stalls = 0;
    };

    // Quanto um tique chegou atrasado (0 ou negativo = na hora).
    void add(qint64 lateMs);
    // O que juntou desde o último relatório, se houve travada; recomeça a conta.
    std::optional<Report> take();

private:
    Report m_current;
};

} // namespace fourclip
