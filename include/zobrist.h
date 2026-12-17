// zobrist.h — Zobrist hashing for transposition table lookups
#pragma once
#include "board.h"
#include <cstdint>

namespace chess {

// A Zobrist hash is a 64-bit fingerprint of a position built by XOR-ing
// together a random number for each (piece, square) currently occupied,
// plus randoms for side-to-move, castling rights, and en-passant file.
// XOR is used because making/unmaking a move only touches a handful of
// these components, so the hash of the resulting position can in principle
// be updated incrementally — this engine recomputes it fresh each call for
// simplicity, which is the one place raw speed was traded for clarity.
uint64_t computeHash(const Board& b);

} // namespace chess
