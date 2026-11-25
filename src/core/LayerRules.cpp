#include "LayerRules.h"

#include <QCoreApplication>
#include <QHash>
#include <QSet>

#include <algorithm>

namespace fourclip {
namespace LayerRules {

namespace {

using LayerGraph = QHash<InputId, QList<InputId>>; // input -> inputs usados como camada

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(LayerRules)
};

QList<InputId> layerInputs(const Input &input)
{
    QList<InputId> ids;
    for (const InputLayer &layer : input.layers)
        ids.append(layer.input);
    return ids;
}

// Grafo do projeto com a versão nova de `input` no lugar da antiga.
LayerGraph graphOf(const Input &input, const QList<Input> &all)
{
    LayerGraph graph;
    for (const Input &other : all)
        graph.insert(other.id, layerInputs(other));
    graph.insert(input.id, layerInputs(input));
    return graph;
}

// `from` chega a `target` seguindo camadas? `visited` evita voltas em ciclos antigos.
bool reaches(const LayerGraph &graph, InputId from, InputId target, QSet<InputId> &visited)
{
    if (from == target)
        return true;
    if (visited.contains(from))
        return false;
    visited.insert(from);
    for (InputId next : graph.value(from)) {
        if (reaches(graph, next, target, visited))
            return true;
    }
    return false;
}

bool exists(InputId id, const QList<Input> &all)
{
    return std::any_of(all.cbegin(), all.cend(), [id](const Input &other) { return other.id == id; });
}

// Regras que olham só uma camada (sem o grafo).
QString checkLayer(const Input &input, InputId layer, const QList<Input> &all, QSet<InputId> &seen)
{
    if (layer == input.id)
        return Text::tr("Um input não pode ser camada de si mesmo.");
    if (!exists(layer, all))
        return Text::tr("Uma das camadas usa um input que não existe mais.");
    if (seen.contains(layer))
        return Text::tr("O mesmo input aparece duas vezes nas camadas.");
    seen.insert(layer);
    return {};
}

} // namespace

QString validate(const Input &input, const QList<Input> &all)
{
    if (input.layers.size() > InputLayer::MaxPerInput)
        return Text::tr("Use no máximo %1 camadas por input.").arg(InputLayer::MaxPerInput);

    QSet<InputId> seen;
    for (const InputLayer &layer : input.layers) {
        const QString problem = checkLayer(input, layer.input, all, seen);
        if (!problem.isEmpty())
            return problem;
    }

    const LayerGraph graph = graphOf(input, all);
    for (const InputLayer &layer : input.layers) {
        QSet<InputId> visited;
        if (reaches(graph, layer.input, input.id, visited))
            return Text::tr("As camadas formam um ciclo: um input acabaria dentro dele mesmo.");
    }
    return {};
}

} // namespace LayerRules
} // namespace fourclip
