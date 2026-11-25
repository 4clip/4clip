#pragma once

#include "InputId.h"

#include <QString>

namespace fourclip {

// O que uma saída externa mostra. Valores novos no fim (ficam gravados no preset pela chave).
struct OutputSource
{
    enum class Kind { Program, Preview, Multiview, Input, None };

    Kind kind = Kind::Program;
    InputId input = NoInput; // só em Kind::Input

    bool operator==(const OutputSource &) const = default;

    static OutputSource program() { return {Kind::Program, NoInput}; }
    static OutputSource preview() { return {Kind::Preview, NoInput}; }
    static OutputSource multiview() { return {Kind::Multiview, NoInput}; }
    static OutputSource none() { return {Kind::None, NoInput}; }
    static OutputSource ofInput(InputId id) { return {Kind::Input, id}; }

    // "program", "preview", "multiview", "none", "input:7". Chave inválida: none() e *ok = false.
    QString key() const;
    static OutputSource fromKey(const QString &key, bool *ok = nullptr);
};

} // namespace fourclip
