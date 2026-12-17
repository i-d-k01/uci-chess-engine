// board.cpp
#include "board.h"
#include <sstream>
#include <cctype>
#include <iostream>

namespace chess {

Board Board::startPosition() {
    return fromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

Board Board::fromFen(const std::string& fen) {
    Board b;
    b.squares.fill(EMPTY);
    std::istringstream iss(fen);
    std::string placement, active, castling, epStr;
    int halfmove = 0, fullmove = 1;
    iss >> placement >> active >> castling >> epStr;
    if (!(iss >> halfmove)) halfmove = 0;
    if (!(iss >> fullmove)) fullmove = 1;

    // --- Piece placement: FEN ranks go 8 -> 1, files a -> h ---
    int rank = 7, file = 0;
    for (char c : placement) {
        if (c == '/') { rank--; file = 0; }
        else if (isdigit(static_cast<unsigned char>(c))) { file += c - '0'; }
        else { b.squares[square(file, rank)] = charToPiece(c); file++; }
    }

    b.sideToMove = (active == "w") ? WHITE : BLACK;

    b.castleRights = 0;
    for (char c : castling) {
        if (c == 'K') b.castleRights |= WK_CASTLE;
        if (c == 'Q') b.castleRights |= WQ_CASTLE;
        if (c == 'k') b.castleRights |= BK_CASTLE;
        if (c == 'q') b.castleRights |= BQ_CASTLE;
    }

    b.enPassantSquare = stringToSquare(epStr);
    b.halfmoveClock = halfmove;
    b.fullmoveNumber = fullmove;
    return b;
}

std::string Board::toFen() const {
    std::ostringstream oss;
    for (int rank = 7; rank >= 0; rank--) {
        int emptyCount = 0;
        for (int file = 0; file < 8; file++) {
            int p = squares[square(file, rank)];
            if (p == EMPTY) { emptyCount++; continue; }
            if (emptyCount) { oss << emptyCount; emptyCount = 0; }
            oss << pieceToChar(p);
        }
        if (emptyCount) oss << emptyCount;
        if (rank > 0) oss << '/';
    }
    oss << (sideToMove == WHITE ? " w " : " b ");
    std::string cr;
    if (castleRights & WK_CASTLE) cr += 'K';
    if (castleRights & WQ_CASTLE) cr += 'Q';
    if (castleRights & BK_CASTLE) cr += 'k';
    if (castleRights & BQ_CASTLE) cr += 'q';
    oss << (cr.empty() ? "-" : cr) << ' ';
    oss << squareToString(enPassantSquare) << ' ' << halfmoveClock << ' ' << fullmoveNumber;
    return oss.str();
}

int Board::kingSquare(Color c) const {
    int target = makePiece(c, KING);
    for (int sq = 0; sq < 64; sq++)
        if (squares[sq] == target) return sq;
    return NO_SQUARE; // should never happen in a legal position
}

Board Board::applyMove(const Move& m) const {
    Board b = *this;
    Color us = sideToMove;
    Color them = static_cast<Color>(1 - us);

    // Any capture or pawn move resets the 50-move counter.
    bool isPawnMove = pieceType(m.movedPiece) == PAWN;
    b.halfmoveClock = (isPawnMove || m.isCapture()) ? 0 : halfmoveClock + 1;

    // --- En passant capture removes a pawn NOT on the destination square ---
    if (m.flag == EN_PASSANT) {
        int capturedSq = square(fileOf(m.to), rankOf(m.from));
        b.squares[capturedSq] = EMPTY;
    }

    b.squares[m.from] = EMPTY;
    b.squares[m.to] = m.isPromotion() ? makePiece(us, m.promotionType()) : m.movedPiece;

    // --- Castling: also move the rook ---
    if (m.flag == KING_CASTLE) {
        int rookFrom = (us == WHITE) ? H1 : H8;
        int rookTo   = (us == WHITE) ? F1 : F8;
        b.squares[rookTo] = b.squares[rookFrom];
        b.squares[rookFrom] = EMPTY;
    } else if (m.flag == QUEEN_CASTLE) {
        int rookFrom = (us == WHITE) ? A1 : A8;
        int rookTo   = (us == WHITE) ? D1 : D8;
        b.squares[rookTo] = b.squares[rookFrom];
        b.squares[rookFrom] = EMPTY;
    }

    // --- Update castling rights: king or rook moving/being captured revokes them ---
    auto revoke = [&](int sq) {
        if (sq == E1) b.castleRights &= ~(WK_CASTLE | WQ_CASTLE);
        else if (sq == E8) b.castleRights &= ~(BK_CASTLE | BQ_CASTLE);
        else if (sq == A1) b.castleRights &= ~WQ_CASTLE;
        else if (sq == H1) b.castleRights &= ~WK_CASTLE;
        else if (sq == A8) b.castleRights &= ~BQ_CASTLE;
        else if (sq == H8) b.castleRights &= ~BK_CASTLE;
    };
    revoke(m.from);
    revoke(m.to);

    // --- En passant target square: only set right after a double pawn push ---
    b.enPassantSquare = NO_SQUARE;
    if (m.flag == DOUBLE_PAWN_PUSH) {
        b.enPassantSquare = square(fileOf(m.from), (rankOf(m.from) + rankOf(m.to)) / 2);
    }

    if (us == BLACK) b.fullmoveNumber++;
    b.sideToMove = them;
    return b;
}

void Board::print() const {
    std::cout << "\n";
    for (int rank = 7; rank >= 0; rank--) {
        std::cout << (rank + 1) << " ";
        for (int file = 0; file < 8; file++) {
            std::cout << pieceToChar(squares[square(file, rank)]) << ' ';
        }
        std::cout << "\n";
    }
    std::cout << "  a b c d e f g h\n";
    std::cout << (sideToMove == WHITE ? "White" : "Black") << " to move";
    if (enPassantSquare != NO_SQUARE) std::cout << " | en passant: " << squareToString(enPassantSquare);
    std::cout << " | castling: ";
    if (castleRights & WK_CASTLE) std::cout << 'K';
    if (castleRights & WQ_CASTLE) std::cout << 'Q';
    if (castleRights & BK_CASTLE) std::cout << 'k';
    if (castleRights & BQ_CASTLE) std::cout << 'q';
    if (castleRights == 0) std::cout << '-';
    std::cout << "\n\n";
}

} // namespace chess
