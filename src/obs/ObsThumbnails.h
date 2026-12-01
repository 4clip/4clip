#pragma once

#include <QImage>
#include <QList>
#include <QMutex>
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
// setKeys e setCanvas na thread do Qt. capture roda na thread de vídeo da libobs: entra no
// contexto gráfico por conta própria. As duas se esperam (m_slots) para não se cruzarem.
class ObsThumbnails
{
public:
    // Fonte a desenhar para uma chave (nullptr: quadro preto). A chave ProgramThumbnailKey
    // desenha a saída final e não consulta esta função.
    using SourceForKey = std::function<obs_source_t *(int key)>;

    // Tamanho de cada chave pela proporção do projeto (ThumbnailSizes): cartões pequenos, preview e
    // program grandes. Trocar o canvas refaz as texturas.
    // `pixelRatio`: densidade da tela principal (ThumbnailSizes::forKey).
    ObsThumbnails(QSize canvas, double pixelRatio);
    ~ObsThumbnails();
    ObsThumbnails(const ObsThumbnails &) = delete;
    ObsThumbnails &operator=(const ObsThumbnails &) = delete;

    void setKeys(const QList<int> &keys);
    void setCanvas(QSize canvas);
    bool isEmpty() const;
    QList<int> keys() const;

    // Entrega o que foi desenhado no ciclo anterior e desenha só as chaves de `due`
    // (ThumbnailRotation): cada chave desenhada sai no ciclo seguinte.
    QList<QPair<int, QImage>> capture(const SourceForKey &sourceFor, const QList<int> &due);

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
    static QImage read(Slot &slot);
    void render(Slot &slot, int key, obs_source_t *source) const;

    QSize m_canvas;
    double m_pixelRatio;
    mutable QMutex m_slotsMutex;
    std::map<int, Slot> m_slots;
};

} // namespace fourclip
