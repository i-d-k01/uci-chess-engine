// perft.h — Move generator correctness testing
#pragma once
#include "board.h"
#include <cstdint>

namespace chess {

// Counts the number of leaf nodes reachable in exactly `depth` plies from
// `b`. This is THE standard technique for validating a chess move generator:
// the correct node counts for the standard starting position are publicly
// known (depth 1: 20, depth 2: 400, depth 3: 8,902, depth 4: 197,281,
// depth 5: 4,865,609, ...). Any bug in move generation — a missed en
// passant, a castling-through-check error, an illegal promotion — will
// show up as a wrong count almost immediately.
uint64_t perft(const Board& b, int depth);

// Same as perft, but prints the node count contributed by each legal move
// at the root. Used to bisect exactly which move is generating an incorrect
// subtree when perft() disagrees with the known-correct value.
void perftDivide(const Board& b, int depth);

} // namespace chess
