#include "QrPenalty.h"

#include "QrCode.h"

#include <array>
#include <cstdlib>
#include <functional>

namespace fourclip::QrPenalty {

namespace {

constexpr int RunPenalty = 3;
constexpr int RunMinimum = 5;
constexpr int BlockPenalty = 3;
constexpr int FinderLikePenalty = 40;
constexpr int BalancePenalty = 10;

// O padrão de localizador (escuro 1:1:3:1:1) com 4 claros antes ou depois.
constexpr std::array<bool, 11> FinderThenLight{true, false, true, true, true, false, true, false, false, false, false};
constexpr std::array<bool, 11> LightThenFinder{false, false, false, false, true, false, true, true, true, false, true};

// Lê o módulo `index` da linha (ou coluna) `line`.
using LineReader = std::function<bool(int line, int index)>;

int runsIn(int size, const LineReader &read)
{
    int penalty = 0;
    for (int line = 0; line < size; ++line) {
        int run = 1;
        for (int index = 1; index <= size; ++index) {
            if (index < size && read(line, index) == read(line, index - 1)) {
                ++run;
                continue;
            }
            if (run >= RunMinimum)
                penalty += RunPenalty + run - RunMinimum;
            run = 1;
        }
    }
    return penalty;
}

bool matchesAt(int line, int start, const std::array<bool, 11> &pattern, const LineReader &read)
{
    for (std::size_t offset = 0; offset < pattern.size(); ++offset) {
        if (read(line, start + int(offset)) != pattern[offset])
            return false;
    }
    return true;
}

int finderLikeIn(int size, const LineReader &read)
{
    int penalty = 0;
    for (int line = 0; line < size; ++line) {
        for (int start = 0; start + int(FinderThenLight.size()) <= size; ++start) {
            if (matchesAt(line, start, FinderThenLight, read))
                penalty += FinderLikePenalty;
            if (matchesAt(line, start, LightThenFinder, read))
                penalty += FinderLikePenalty;
        }
    }
    return penalty;
}

int blocks(const QrCode &code)
{
    int penalty = 0;
    for (int y = 0; y + 1 < code.size(); ++y) {
        for (int x = 0; x + 1 < code.size(); ++x) {
            const bool color = code.isDark(x, y);
            if (code.isDark(x + 1, y) == color && code.isDark(x, y + 1) == color && code.isDark(x + 1, y + 1) == color)
                penalty += BlockPenalty;
        }
    }
    return penalty;
}

int balance(const QrCode &code)
{
    int dark = 0;
    for (int y = 0; y < code.size(); ++y) {
        for (int x = 0; x < code.size(); ++x)
            dark += code.isDark(x, y) ? 1 : 0;
    }
    const int total = code.size() * code.size();
    const int percent = dark * 100 / total;
    return std::abs(percent - 50) / 5 * BalancePenalty;
}

} // namespace

int of(const QrCode &code)
{
    const LineReader rows = [&code](int line, int index) { return code.isDark(index, line); };
    const LineReader columns = [&code](int line, int index) { return code.isDark(line, index); };
    return runsIn(code.size(), rows) + runsIn(code.size(), columns) + blocks(code) + finderLikeIn(code.size(), rows)
        + finderLikeIn(code.size(), columns) + balance(code);
}

} // namespace fourclip::QrPenalty
