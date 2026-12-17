// movegen.h — Pseudo-legal and legal move generation
#pragma once
#include "board.h"
#include <vector>

namespace chess {

// True if `sq` is attacked by any piece of color `byColor` in this position.
// Used both for check detection and for validating castling paths.
bool isSquareAttacked(const Board& b, int sq, Color byColor);

inline bool inCheck(const Board& b, Color c) {
    return isSquareAttacked(b, b.kingSquare(c), static_cast<Color>(1 - c));
}

// All moves that follow piece movement rules, WITHOUT checking whether the
// mover's own king ends up in check (that filter is applied separately in
// generateLegalMoves — keeping them separate makes both easier to test).
std::vector<Move> generatePseudoLegalMoves(const Board& b);

// The set of moves actually legal to play in this position.
std::vector<Move> generateLegalMoves(const Board& b);

} // namespace chess
