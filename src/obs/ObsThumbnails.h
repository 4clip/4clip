#pragma once

#include <QImage>
#include <QList>
#include <QPair>
#include <QSize>

#include <obs.hpp>

#include <functional>
#include <map>

namespace fourclip {

// Renderiza miniaturas fora da tela: cada chave vira uma textura pequena que é copiada
// para a memória e entregue como QImage. A leitura usa o quadro do ciclo anterior,
// para a CPU não esperar a GPU terminar o quadro atual.
//
// Chamar só na thread do Qt; os métodos entram no contexto gráfico da libobs por conta própria.
class ObsThumbnails
{
public:
    // Fonte a desenhar para uma chave (nullptr: quadro preto). A chave ProgramThumbnailKey
    // desenha a saída final e não consulta esta função.
    using SourceForKey = std::function<obs_source_t *(int key)>;

    // Tamanho de cada chave pela proporção do projeto (ThumbnailSizes): cartões pequenos, preview e
    // program grandes. Trocar o canvas refaz as texturas.
    explicit ObsThumbnails(QSize canvas);
    ~ObsThumbnails();
    ObsThumbnails(const ObsThumbnails &) = delete;
    ObsThumbnails &operator=(const ObsThumbnails &) = delete;

    void setKeys(const QList<int> &keys);
    void setCanvas(QSize canvas);
    bool isEmpty() const { return m_slots.empty(); }
    QList<int> keys() const;

    QList<QPair<int, QImage>> capture(const SourceForKey &sourceFor);

private:
    struct Slot
    {
        gs_texrender_t *render = nullptr;
        gs_stagesurf_t *stage = nullptr;
        QSize size;
        bool staged = false;
    };

    Slot createSlot(int key) const;
    static void destroySlot(Slot &slot);
    QImage read(Slot &slot) const;
    void render(Slot &slot, int key, obs_source_t *source) const;

    QSize m_canvas;
    std::map<int, Slot> m_slots;
};

} // namespace fourclip
