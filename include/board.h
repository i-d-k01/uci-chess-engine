// board.h — Board state representation
#pragma once
#include "types.h"
#include <array>
#include <string>

namespace chess {

struct Board {
    std::array<int8_t, 64> squares{};  // piece on each square, or EMPTY
    Color sideToMove = WHITE;
    uint8_t castleRights = WK_CASTLE | WQ_CASTLE | BK_CASTLE | BQ_CASTLE;
    int8_t enPassantSquare = NO_SQUARE;
    int halfmoveClock = 0;   // for 50-move rule
    int fullmoveNumber = 1;

    static Board startPosition();
    static Board fromFen(const std::string& fen);
    std::string toFen() const;

    int pieceAt(int sq) const { return squares[sq]; }
    int kingSquare(Color c) const;

    // Returns a NEW board with the move applied. Pure/functional style:
    // chosen deliberately over in-place make/unmake to eliminate an entire
    // class of "forgot to undo a field" bugs, at a small, acceptable
    // performance cost for an engine of this search depth.
    Board applyMove(const Move& m) const;

    void print() const;
};

} // namespace chess
