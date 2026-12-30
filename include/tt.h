// tt.h — Transposition table
#pragma once
#include "types.h"
#include <cstdint>
#include <vector>
#include <algorithm>
namespace chess {

enum TTFlag : uint8_t { TT_EXACT, TT_LOWERBOUND, TT_UPPERBOUND };

struct TTEntry {
    uint64_t key = 0;
    int depth = -1;
    int score = 0;
    TTFlag flag = TT_EXACT;
    Move bestMove;
    bool valid = false;
};

// A fixed-size hash table storing previously-searched positions so that
// transpositions (the same position reached via different move orders —
// extremely common in chess) are looked up instead of re-searched from
// scratch. Index is `key % size`; a colliding entry is simply overwritten
// ("always-replace" scheme) — simple, and effective enough at this engine's
// search depths that a more elaborate replacement policy isn't worth the
// added complexity.
class TranspositionTable {
public:
    explicit TranspositionTable(size_t sizeMb = 32) {
        size_t numEntries = (sizeMb * 1024 * 1024) / sizeof(TTEntry);
        table.resize(numEntries);
    }

    void store(uint64_t key, int depth, int score, TTFlag flag, const Move& best) {
        TTEntry& e = table[key % table.size()];
        e = {key, depth, score, flag, best, true};
    }

    const TTEntry* probe(uint64_t key) const {
        const TTEntry& e = table[key % table.size()];
        return (e.valid && e.key == key) ? &e : nullptr;
    }

    void clear() { std::fill(table.begin(), table.end(), TTEntry{}); }

private:
    std::vector<TTEntry> table;
};

} // namespace chess
