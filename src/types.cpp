// types.cpp
#include "types.h"
#include <cctype>

namespace chess {

std::string squareToString(int sq) {
    if (sq == NO_SQUARE) return "-";
    std::string s;
    s += char('a' + fileOf(sq));
    s += char('1' + rankOf(sq));
    return s;
}

int stringToSquare(const std::string& s) {
    if (s.size() < 2 || s == "-") return NO_SQUARE;
    int file = s[0] - 'a';
    int rank = s[1] - '1';
    if (!onBoard(file, rank)) return NO_SQUARE;
    return square(file, rank);
}

char pieceToChar(int piece) {
    static const char chars[12] = {'P','N','B','R','Q','K','p','n','b','r','q','k'};
    if (piece == EMPTY) return '.';
    return chars[piece];
}

int charToPiece(char c) {
    switch (c) {
        case 'P': return W_PAWN; case 'N': return W_KNIGHT; case 'B': return W_BISHOP;
        case 'R': return W_ROOK; case 'Q': return W_QUEEN;  case 'K': return W_KING;
        case 'p': return B_PAWN; case 'n': return B_KNIGHT; case 'b': return B_BISHOP;
        case 'r': return B_ROOK; case 'q': return B_QUEEN;  case 'k': return B_KING;
        default: return EMPTY;
    }
}

std::string Move::toUci() const {
    std::string s = squareToString(from) + squareToString(to);
    if (isPromotion()) {
        switch (promotionType()) {
            case KNIGHT: s += 'n'; break;
            case BISHOP: s += 'b'; break;
            case ROOK:   s += 'r'; break;
            case QUEEN:  s += 'q'; break;
            default: break;
        }
    }
    return s;
}

} // namespace chess
