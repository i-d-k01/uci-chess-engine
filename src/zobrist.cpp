// zobrist.cpp
#include "zobrist.h"
#include <random>

namespace chess {

namespace {

struct ZobristKeys {
    uint64_t pieceSquare[12][64];
    uint64_t castling[16];
    uint64_t enPassantFile[8];
    uint64_t sideToMove;

    ZobristKeys() {
        // Fixed seed: deterministic hashes make debugging reproducible
        // (a run that finds a TT bug can be replayed exactly).
        std::mt19937_64 rng(0x9E3779B97F4A7C15ULL);
        std::uniform_int_distribution<uint64_t> dist;
        for (auto& row : pieceSquare) for (auto& v : row) v = dist(rng);
        for (auto& v : castling) v = dist(rng);
        for (auto& v : enPassantFile) v = dist(rng);
        sideToMove = dist(rng);
    }
};

const ZobristKeys& keys() {
    static ZobristKeys k;
    return k;
}

} // namespace

uint64_t computeHash(const Board& b) {
    const ZobristKeys& k = keys();
    uint64_t h = 0;
    for (int sq = 0; sq < 64; sq++) {
        int p = b.pieceAt(sq);
        if (p != EMPTY) h ^= k.pieceSquare[p][sq];
    }
    h ^= k.castling[b.castleRights & 0xF];
    if (b.enPassantSquare != NO_SQUARE) h ^= k.enPassantFile[fileOf(b.enPassantSquare)];
    if (b.sideToMove == BLACK) h ^= k.sideToMove;
    return h;
}

} // namespace chess
