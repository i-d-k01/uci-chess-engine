// movegen.cpp
#include "movegen.h"

namespace chess {

namespace {

const int KNIGHT_OFFSETS[8][2] = {
    {1,2},{2,1},{2,-1},{1,-2},{-1,-2},{-2,-1},{-2,1},{-1,2}
};
const int KING_OFFSETS[8][2] = {
    {1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1}
};
const int BISHOP_DIRS[4][2] = { {1,1},{1,-1},{-1,1},{-1,-1} };
const int ROOK_DIRS[4][2]   = { {1,0},{-1,0},{0,1},{0,-1} };

// Ray-cast from `sq` in each given direction until hitting the edge of the
// board or a piece; used for both attack detection and move generation for
// bishops/rooks/queens.
template <typename F>
void forEachRay(int sq, const int dirs[][2], int numDirs, F&& visit) {
    int f0 = fileOf(sq), r0 = rankOf(sq);
    for (int d = 0; d < numDirs; d++) {
        int f = f0 + dirs[d][0], r = r0 + dirs[d][1];
        while (onBoard(f, r)) {
            if (!visit(square(f, r))) break; // visitor returns false to stop the ray
            f += dirs[d][0];
            r += dirs[d][1];
        }
    }
}

} // namespace

bool isSquareAttacked(const Board& b, int sq, Color byColor) {
    int f0 = fileOf(sq), r0 = rankOf(sq);

    // --- Pawn attacks: look one rank "backward" from the attacker's view ---
    int pawnDir = (byColor == WHITE) ? -1 : 1; // white pawns attack upward, so look down
    for (int df : {-1, 1}) {
        int f = f0 + df, r = r0 + pawnDir;
        if (onBoard(f, r) && b.pieceAt(square(f, r)) == makePiece(byColor, PAWN)) return true;
    }

    // --- Knight attacks ---
    for (auto& o : KNIGHT_OFFSETS) {
        int f = f0 + o[0], r = r0 + o[1];
        if (onBoard(f, r) && b.pieceAt(square(f, r)) == makePiece(byColor, KNIGHT)) return true;
    }

    // --- King attacks (adjacency) ---
    for (auto& o : KING_OFFSETS) {
        int f = f0 + o[0], r = r0 + o[1];
        if (onBoard(f, r) && b.pieceAt(square(f, r)) == makePiece(byColor, KING)) return true;
    }

    // --- Sliding pieces: bishop/queen on diagonals, rook/queen on files/ranks ---
    bool found = false;
    forEachRay(sq, BISHOP_DIRS, 4, [&](int s) {
        int p = b.pieceAt(s);
        if (p == EMPTY) return true; // keep scanning along the ray
        if (pieceColor(p) == byColor && (pieceType(p) == BISHOP || pieceType(p) == QUEEN)) found = true;
        return false; // blocked — stop this ray regardless of whether it was the attacker
    });
    if (found) return true;

    forEachRay(sq, ROOK_DIRS, 4, [&](int s) {
        int p = b.pieceAt(s);
        if (p == EMPTY) return true;
        if (pieceColor(p) == byColor && (pieceType(p) == ROOK || pieceType(p) == QUEEN)) found = true;
        return false;
    });
    return found;
}

std::vector<Move> generatePseudoLegalMoves(const Board& b) {
    std::vector<Move> moves;
    moves.reserve(48);
    Color us = b.sideToMove;
    Color them = static_cast<Color>(1 - us);

    for (int sq = 0; sq < 64; sq++) {
        int piece = b.pieceAt(sq);
        if (piece == EMPTY || pieceColor(piece) != us) continue;
        PieceType type = pieceType(piece);
        int f0 = fileOf(sq), r0 = rankOf(sq);

        if (type == PAWN) {
            int dir = (us == WHITE) ? 1 : -1;
            int startRank = (us == WHITE) ? 1 : 6;
            int promoRank = (us == WHITE) ? 7 : 0;

            // Single push
            int r1 = r0 + dir;
            if (onBoard(f0, r1) && b.pieceAt(square(f0, r1)) == EMPTY) {
                int to = square(f0, r1);
                if (r1 == promoRank) {
                    for (int flag : {PROMO_Q, PROMO_R, PROMO_B, PROMO_N})
                        moves.push_back({(int8_t)sq, (int8_t)to, (int8_t)flag, (int8_t)piece, EMPTY});
                } else {
                    moves.push_back({(int8_t)sq, (int8_t)to, QUIET, (int8_t)piece, EMPTY});
                    // Double push, only from the starting rank and only if both squares are empty
                    int r2 = r0 + 2 * dir;
                    if (r0 == startRank && b.pieceAt(square(f0, r2)) == EMPTY) {
                        moves.push_back({(int8_t)sq, (int8_t)square(f0, r2), DOUBLE_PAWN_PUSH, (int8_t)piece, EMPTY});
                    }
                }
            }
            // Captures (including en passant)
            for (int df : {-1, 1}) {
                int f1 = f0 + df;
                if (!onBoard(f1, r1)) continue;
                int to = square(f1, r1);
                int target = b.pieceAt(to);
                if (target != EMPTY && pieceColor(target) == them) {
                    if (r1 == promoRank) {
                        for (int flag : {PROMO_Q_CAPTURE, PROMO_R_CAPTURE, PROMO_B_CAPTURE, PROMO_N_CAPTURE})
                            moves.push_back({(int8_t)sq, (int8_t)to, (int8_t)flag, (int8_t)piece, (int8_t)target});
                    } else {
                        moves.push_back({(int8_t)sq, (int8_t)to, CAPTURE, (int8_t)piece, (int8_t)target});
                    }
                } else if (to == b.enPassantSquare) {
                    int capturedSq = square(f1, r0);
                    moves.push_back({(int8_t)sq, (int8_t)to, EN_PASSANT, (int8_t)piece, (int8_t)b.pieceAt(capturedSq)});
                }
            }
        }
        else if (type == KNIGHT) {
            for (auto& o : KNIGHT_OFFSETS) {
                int f = f0 + o[0], r = r0 + o[1];
                if (!onBoard(f, r)) continue;
                int to = square(f, r);
                int target = b.pieceAt(to);
                if (target == EMPTY) moves.push_back({(int8_t)sq, (int8_t)to, QUIET, (int8_t)piece, EMPTY});
                else if (pieceColor(target) == them) moves.push_back({(int8_t)sq, (int8_t)to, CAPTURE, (int8_t)piece, (int8_t)target});
            }
        }
        else if (type == KING) {
            for (auto& o : KING_OFFSETS) {
                int f = f0 + o[0], r = r0 + o[1];
                if (!onBoard(f, r)) continue;
                int to = square(f, r);
                int target = b.pieceAt(to);
                if (target == EMPTY) moves.push_back({(int8_t)sq, (int8_t)to, QUIET, (int8_t)piece, EMPTY});
                else if (pieceColor(target) == them) moves.push_back({(int8_t)sq, (int8_t)to, CAPTURE, (int8_t)piece, (int8_t)target});
            }
            // --- Castling ---
            bool kingside  = (us == WHITE) ? (b.castleRights & WK_CASTLE) : (b.castleRights & BK_CASTLE);
            bool queenside = (us == WHITE) ? (b.castleRights & WQ_CASTLE) : (b.castleRights & BQ_CASTLE);
            int rank = (us == WHITE) ? 0 : 7;
            int e = square(4, rank), f = square(5, rank), g = square(6, rank);
            int d = square(3, rank), c = square(2, rank), bSq = square(1, rank);

            if (kingside && b.pieceAt(f) == EMPTY && b.pieceAt(g) == EMPTY &&
                !isSquareAttacked(b, e, them) && !isSquareAttacked(b, f, them) && !isSquareAttacked(b, g, them)) {
                moves.push_back({(int8_t)e, (int8_t)g, KING_CASTLE, (int8_t)piece, EMPTY});
            }
            if (queenside && b.pieceAt(d) == EMPTY && b.pieceAt(c) == EMPTY && b.pieceAt(bSq) == EMPTY &&
                !isSquareAttacked(b, e, them) && !isSquareAttacked(b, d, them) && !isSquareAttacked(b, c, them)) {
                moves.push_back({(int8_t)e, (int8_t)c, QUEEN_CASTLE, (int8_t)piece, EMPTY});
            }
        }
        else { // sliding pieces: bishop, rook, queen
            const int (*dirs)[2] = nullptr;
            int numDirs = 0;
            if (type == BISHOP) { dirs = BISHOP_DIRS; numDirs = 4; }
            else if (type == ROOK) { dirs = ROOK_DIRS; numDirs = 4; }
            else { // queen: combine both direction sets
                for (int i = 0; i < 4; i++) {
                    forEachRay(sq, BISHOP_DIRS + i, 1, [&](int s) {
                        int target = b.pieceAt(s);
                        if (target == EMPTY) { moves.push_back({(int8_t)sq,(int8_t)s,QUIET,(int8_t)piece,EMPTY}); return true; }
                        if (pieceColor(target) == them) moves.push_back({(int8_t)sq,(int8_t)s,CAPTURE,(int8_t)piece,(int8_t)target});
                        return false;
                    });
                    forEachRay(sq, ROOK_DIRS + i, 1, [&](int s) {
                        int target = b.pieceAt(s);
                        if (target == EMPTY) { moves.push_back({(int8_t)sq,(int8_t)s,QUIET,(int8_t)piece,EMPTY}); return true; }
                        if (pieceColor(target) == them) moves.push_back({(int8_t)sq,(int8_t)s,CAPTURE,(int8_t)piece,(int8_t)target});
                        return false;
                    });
                }
                continue;
            }
            forEachRay(sq, dirs, numDirs, [&](int s) {
                int target = b.pieceAt(s);
                if (target == EMPTY) { moves.push_back({(int8_t)sq,(int8_t)s,QUIET,(int8_t)piece,EMPTY}); return true; }
                if (pieceColor(target) == them) moves.push_back({(int8_t)sq,(int8_t)s,CAPTURE,(int8_t)piece,(int8_t)target});
                return false;
            });
        }
    }
    return moves;
}

std::vector<Move> generateLegalMoves(const Board& b) {
    std::vector<Move> legal;
    Color us = b.sideToMove;
    for (const Move& m : generatePseudoLegalMoves(b)) {
        Board after = b.applyMove(m);
        if (!isSquareAttacked(after, after.kingSquare(us), static_cast<Color>(1 - us))) {
            legal.push_back(m);
        }
    }
    return legal;
}

} // namespace chess
