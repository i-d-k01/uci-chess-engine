// eval.cpp
#include "eval.h"

namespace chess {

namespace {

constexpr int MATERIAL[6] = { 100, 320, 330, 500, 900, 0 }; // P N B R Q K

// Piece-square tables, indexed a1=0 ... h8=63 (rank 1 first, rank 8 last) to
// match this engine's square numbering. Values encode standard positional
// heuristics: pawns want to advance and control the center, knights want to
// avoid the rim ("a knight on the rim is dim"), bishops want open diagonals,
// rooks want open files and the 7th rank, the queen mildly prefers the
// center, and the king wants safety in the middlegame but activity once
// material thins out in the endgame.

const int PAWN_PST[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
     5, 10, 10,-20,-20, 10, 10,  5,
     5, -5,-10,  0,  0,-10, -5,  5,
     0,  0,  0, 20, 20,  0,  0,  0,
     5,  5, 10, 25, 25, 10,  5,  5,
    10, 10, 20, 30, 30, 20, 10, 10,
    50, 50, 50, 50, 50, 50, 50, 50,
     0,  0,  0,  0,  0,  0,  0,  0,
};
const int KNIGHT_PST[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50,
};
const int BISHOP_PST[64] = {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  5,  0,  0,  0,  0,  5,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  0, 10, 10, 10, 10,  0,-10,
    -10,  5,  5, 10, 10,  5,  5,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -20,-10,-10,-10,-10,-10,-10,-20,
};
const int ROOK_PST[64] = {
      0,  0,  5, 10, 10,  5,  0,  0,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
      5, 10, 10, 10, 10, 10, 10,  5,
      0,  0,  0,  0,  0,  0,  0,  0,
};
const int QUEEN_PST[64] = {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -10,  5,  5,  5,  5,  5,  0,-10,
      0,  0,  5,  5,  5,  5,  0, -5,
     -5,  0,  5,  5,  5,  5,  0, -5,
    -10,  0,  5,  5,  5,  5,  0,-10,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20,
};
const int KING_MID_PST[64] = {
     20, 30, 10,  0,  0, 10, 30, 20,
     20, 20,  0,  0,  0,  0, 20, 20,
    -10,-20,-20,-20,-20,-20,-20,-10,
    -20,-30,-30,-40,-40,-30,-30,-20,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
};
const int KING_END_PST[64] = {
    -50,-30,-30,-30,-30,-30,-30,-50,
    -30,-30,  0,  0,  0,  0,-30,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-20,-10,  0,  0,-10,-20,-30,
    -50,-40,-30,-20,-20,-30,-40,-50,
};

int mirror(int sq) { return square(fileOf(sq), 7 - rankOf(sq)); }

const int* pstFor(PieceType t) {
    switch (t) {
        case PAWN:   return PAWN_PST;
        case KNIGHT: return KNIGHT_PST;
        case BISHOP: return BISHOP_PST;
        case ROOK:   return ROOK_PST;
        case QUEEN:  return QUEEN_PST;
        default:     return nullptr; // king handled separately (phase-blended)
    }
}

} // namespace

int pieceValue(PieceType t) { return MATERIAL[t]; }

int evaluate(const Board& b) {
    int score = 0;

    // Game-phase estimate from remaining non-pawn, non-king material, used
    // to blend the king's piece-square table between "hide in the corner"
    // (middlegame) and "get active" (endgame) — a simple but effective
    // stand-in for a full tapered-eval phase calculation.
    int nonPawnMaterial = 0;
    for (int sq = 0; sq < 64; sq++) {
        int p = b.pieceAt(sq);
        if (p == EMPTY) continue;
        PieceType t = pieceType(p);
        if (t != PAWN && t != KING) nonPawnMaterial += MATERIAL[t];
    }
    constexpr int MAX_NON_PAWN_MATERIAL = 2 * (2*320 + 2*330 + 2*500 + 900); // both sides, full set
    double phase = static_cast<double>(nonPawnMaterial) / MAX_NON_PAWN_MATERIAL; // 1.0 = opening, 0.0 = bare endgame
    if(phase >= 1.0){
        phase = 1.0;
    }
    for (int sq = 0; sq < 64; sq++) {
        int p = b.pieceAt(sq);
        if (p == EMPTY) continue;
        Color c = pieceColor(p);
        PieceType t = pieceType(p);
        int pstSq = (c == WHITE) ? sq : mirror(sq);

        int value = MATERIAL[t];
        if (t == KING) {
            value += static_cast<int>(phase * KING_MID_PST[pstSq] + (1.0 - phase) * KING_END_PST[pstSq]);
        } else {
            value += pstFor(t)[pstSq];
        }

        score += (c == WHITE) ? value : -value;
    }

    // Score so far is from White's perspective; negamax search wants the
    // score from the perspective of the side to move.
    return (b.sideToMove == WHITE) ? score : -score;
}

} // namespace chess
