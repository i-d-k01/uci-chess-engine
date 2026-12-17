// eval.h — Static position evaluation
#pragma once
#include "board.h"

namespace chess {

// Evaluates the position from the perspective of the side to move (positive
// = good for the side to move), in centipawns. Combines raw material count
// with piece-square tables that encode well-established positional
// principles (knights want the center, kings want safety in the middlegame
// but activity in the endgame, etc.) without needing a learned model.
int evaluate(const Board& b);

// Raw material value of a piece type in centipawns — exposed for move
// ordering (MVV-LVA) in the search, which needs the same values eval.cpp
// already defines internally.
int pieceValue(PieceType t);

} // namespace chess
