#pragma once

#include <cstdint>
#include <vector>

namespace fourclip {

// Estado de N buffers pré-alocados de uma fila (os quadros de vídeo ou os blocos de áudio do
// NdiSendWorker): livre → enchendo → pronto → enviando → livre. Os prontos saem na ordem em que
// ficaram prontos. Só os índices; os dados ficam com o dono. Sem trava e sem alocar depois do
// construtor: o dono protege as chamadas com a trava dele.
class NdiBufferSlots
{
public:
    static constexpr int None = -1;

    explicit NdiBufferSlots(int count);

    int count() const { return int(m_states.size()); }
    // Um buffer livre passa a "enchendo"; None se todos estão ocupados.
    int reserve();
    // "Enchendo" → pronto para enviar.
    void publish(int slot);
    // O pronto mais antigo passa a "enviando"; None se nenhum está pronto.
    int takeOldest();
    // "Enchendo" ou "enviando" → livre.
    void release(int slot);
    bool hasReady() const;
    // Algum buffer está sendo enchido ou enviado agora.
    bool anyInUse() const;
    // Os prontos que ainda não saíram voltam a ficar livres (formato novo).
    void dropReady();

private:
    enum class State : std::uint8_t { Free, Filling, Ready, Sending };

    std::vector<State> m_states;
    std::vector<std::uint64_t> m_order; // quando ficou pronto
    std::uint64_t m_next = 0;
};

} // namespace fourclip
