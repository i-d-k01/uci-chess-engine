// perft.cpp
#include "perft.h"
#include "movegen.h"
#include <iostream>

namespace chess {

uint64_t perft(const Board& b, int depth) {
    if (depth == 0) return 1;
    uint64_t nodes = 0;
    for (const Move& m : generateLegalMoves(b)) {
        nodes += perft(b.applyMove(m), depth - 1);
    }
    return nodes;
}

void perftDivide(const Board& b, int depth) {
    uint64_t total = 0;
    for (const Move& m : generateLegalMoves(b)) {
        uint64_t nodes = (depth == 1) ? 1 : perft(b.applyMove(m), depth - 1);
        std::cout << m.toUci() << ": " << nodes << "\n";
        total += nodes;
    }
    std::cout << "Total: " << total << "\n";
}

} // namespace chess
