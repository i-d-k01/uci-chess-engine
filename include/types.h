// types.h — Core types shared across the engine
#pragma once
#include <cstdint>
#include <string>

namespace chess {

// Squares 0-63, a1=0, b1=1, ... h1=7, a2=8, ... h8=63 (standard "little-endian
// rank-file" mapping used by most engines — makes rank/file arithmetic trivial).
enum Square : int {
    A1, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8,
    NO_SQUARE = -1
};

enum Color : int { WHITE = 0, BLACK = 1, NO_COLOR = -1 };

// Piece types (color-agnostic) and full colored pieces.
enum PieceType : int { PAWN = 0, KNIGHT, BISHOP, ROOK, QUEEN, KING, NO_PIECE_TYPE };

// Encode a piece as color*6 + type; EMPTY is a sentinel.
enum Piece : int {
    W_PAWN = 0, W_KNIGHT, W_BISHOP, W_ROOK, W_QUEEN, W_KING,
    B_PAWN, B_KNIGHT, B_BISHOP, B_ROOK, B_QUEEN, B_KING,
    EMPTY = -1
};

inline Color pieceColor(int piece) { return piece < 6 ? WHITE : BLACK; }
inline PieceType pieceType(int piece) { return static_cast<PieceType>(piece % 6); }
inline int makePiece(Color c, PieceType t) { return c == WHITE ? t : t + 6; }

inline int fileOf(int sq) { return sq & 7; }
inline int rankOf(int sq) { return sq >> 3; }
inline int square(int file, int rank) { return rank * 8 + file; }
inline bool onBoard(int file, int rank) { return file >= 0 && file < 8 && rank >= 0 && rank < 8; }

std::string squareToString(int sq);
int stringToSquare(const std::string& s);
char pieceToChar(int piece);
int charToPiece(char c);

// Castling rights bitmask
enum CastleFlag : int { WK_CASTLE = 1, WQ_CASTLE = 2, BK_CASTLE = 4, BQ_CASTLE = 8 };

// Move flags describe "special" move behavior beyond a plain from->to.
enum MoveFlag : int {
    QUIET = 0,
    DOUBLE_PAWN_PUSH,
    KING_CASTLE,
    QUEEN_CASTLE,
    CAPTURE,
    EN_PASSANT,
    PROMO_N, PROMO_B, PROMO_R, PROMO_Q,
    PROMO_N_CAPTURE, PROMO_B_CAPTURE, PROMO_R_CAPTURE, PROMO_Q_CAPTURE
};

struct Move {
    int8_t from = -1;
    int8_t to = -1;
    int8_t flag = QUIET;
    int8_t movedPiece = EMPTY;
    int8_t capturedPiece = EMPTY;

    bool isCapture() const {
        return flag == CAPTURE || flag == EN_PASSANT ||
               (flag >= PROMO_N_CAPTURE && flag <= PROMO_Q_CAPTURE);
    }
    bool isPromotion() const { return flag >= PROMO_N && flag <= PROMO_Q_CAPTURE; }
    PieceType promotionType() const {
        switch (flag) {
            case PROMO_N: case PROMO_N_CAPTURE: return KNIGHT;
            case PROMO_B: case PROMO_B_CAPTURE: return BISHOP;
            case PROMO_R: case PROMO_R_CAPTURE: return ROOK;
            case PROMO_Q: case PROMO_Q_CAPTURE: return QUEEN;
            default: return NO_PIECE_TYPE;
        }
    }
    bool operator==(const Move& o) const {
        return from == o.from && to == o.to && flag == o.flag;
    }
    // Coordinate notation, e.g. "e2e4", "e7e8q" for promotion — the format
    // UCI and this engine's console mode both use for input/output.
    std::string toUci() const;
};

constexpr int MATE_SCORE = 30000;
constexpr int INF_SCORE = 32000;

} // namespace chess
