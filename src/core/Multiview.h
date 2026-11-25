#pragma once

#include "InputId.h"
#include "OutputSource.h"

#include <QList>
#include <QString>
#include <QVariantMap>

#include <array>

namespace fourclip {

// Posição de um quadro na grade do multiview (em células, começando em 0).
struct MultiviewCellRect
{
    int column = 0;
    int row = 0;
    int columnSpan = 1;
    int rowSpan = 1;

    bool operator==(const MultiviewCellRect &) const = default;
};

// Multiview: uma tela com várias fontes ao mesmo tempo, para a equipe acompanhar tudo.
// Cada layout guarda os próprios quadros: trocar de 3×3 para 2×2 e voltar não perde a escolha.
struct MultiviewSettings
{
    // Valores novos no fim; no preset vão pela chave ("2x2", "3x3", "1+7").
    enum class Layout { Grid2x2, Grid3x3, OnePlusSeven };
    static constexpr int LayoutCount = 3;

    Layout layout = Layout::Grid3x3;
    // Quadros escolhidos por layout (índice = Layout). Vazio: o padrão do layout.
    std::array<QList<OutputSource>, LayoutCount> cells;
    bool clock = true;  // hora e tempo no ar
    bool tally = true;  // borda vermelha no ar, verde na próxima
    bool names = true;  // faixa com o nome em cada quadro
    bool meters = false; // medidores de áudio por quadro

    bool operator==(const MultiviewSettings &) const = default;

    static int cellCount(Layout layout);
    // Lado da grade em células (2, 3 ou 4).
    static int gridSize(Layout layout);
    static MultiviewCellRect cellRect(Layout layout, int index);
    // Preview e program primeiro (no 1+7, o program é o quadro grande), depois os inputs na
    // ordem da grade; quadros que sobram ficam vazios.
    static QList<OutputSource> defaultCells(Layout layout, const QList<InputId> &inputs);
    // Os quadros do layout: os escolhidos, completados pelo padrão e cortados no tamanho.
    QList<OutputSource> cellsOf(Layout which, const QList<InputId> &inputs) const;

    static QString layoutKey(Layout layout);
    static bool layoutFromKey(const QString &key, Layout *layout);

    // Chaves: layout, cells ({"3x3": [...]}), clock, tally, names, meters.
    QVariantMap toMap() const;
    static MultiviewSettings fromMap(const QVariantMap &map);
};

} // namespace fourclip
