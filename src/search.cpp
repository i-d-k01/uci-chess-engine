// search.cpp
#include "search.h"
#include "movegen.h"
#include "eval.h"
#include "zobrist.h"
#include <algorithm>
#include <sstream>
#include <cstdlib>

namespace chess {
constexpr int MATE_THRESHOLD = MATE_SCORE -1000 ;

int scoreToTT(int score , int ply){
    if(score > MATE_THRESHOLD){
        return score + ply ;
    }else if (score < -MATE_THRESHOLD){
        return score -ply;
    }
    return score;
}
int scoreFromTT(int score, int ply){
    if(score < -MATE_THRESHOLD){
        return score + ply ;
    }
    else if(score > MATE_THRESHOLD){
        return score -ply;
    }
    return score;
}

bool Search::timeUp() {
    if (!timeBoundedSearch) return false;
    if ((nodeCount & 0x3FF) != 0) return stopped; // only check the clock every 1024 nodes — syscalls aren't free
    double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - startTime).count();
    if (elapsed >= timeLimitSeconds) stopped = true;
    return stopped;
}

void Search::orderMoves(std::vector<Move>& moves, const Move* ttMove) const {
    auto scoreOf = [&](const Move& m) -> int {
        if (ttMove && m == *ttMove) return 1'000'000;
        if (m.isCapture()) {
            int capturedType = (m.flag == EN_PASSANT) ? PAWN : pieceType(m.capturedPiece);
            int victim = pieceValue(static_cast<PieceType>(capturedType));
            int attacker = pieceValue(pieceType(m.movedPiece));
            // MVV-LVA: prioritize capturing valuable pieces with cheap ones.
            return 100'000 + victim * 10 - attacker;
        }
        if (m.isPromotion()) return 90'000 + pieceValue(m.promotionType());
        return 0;
    };
    std::stable_sort(moves.begin(), moves.end(), [&](const Move& a, const Move& b) {
        return scoreOf(a) > scoreOf(b);
    });
}

int Search::quiescence(const Board& b, int alpha, int beta,int ply) {
    nodeCount++;
    if (timeUp()) return evaluate(b);
    bool is_check = inCheck(b, b.sideToMove);
    if( !is_check){
        int standPat = evaluate(b);
        if (standPat >= beta) return beta;
        if (standPat > alpha) alpha = standPat;
    }

    std::vector<Move> moves = generateLegalMoves(b);
    if(moves.empty()){
        if(is_check){
            return -MATE_SCORE + ply;
        }else{
            return 0;
        }
    }
    std::vector<Move> captures;
    captures.reserve(moves.size());
    for (auto& m : moves){
        if (is_check){ 
            captures.push_back(m);
        }else if(m.isCapture() || m.isPromotion()){
            captures.push_back(m);
        }
    }
    orderMoves(captures, nullptr);

    for (const Move& m : captures) {
        int score = -quiescence(b.applyMove(m), -beta, -alpha,ply+1);
        if (stopped) return alpha;
        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }
    return alpha;
}

bool Search::isRepetition(uint64_t key, int halfmoveClock) const{
    int n = static_cast<int>(history.size()) ;
    for(int i = n-2 ; (i >= 0)&& ((n - i) <= halfmoveClock) ; i -= 2){
        if(history[i] == key) return true;
    }
    return false;
}
int Search::negamax(const Board& b, int depth, int alpha, int beta, int ply) {
    nodeCount++;
    if (timeUp()) return evaluate(b);

    uint64_t key = 0;
    if(b.halfmoveClock >= 100){
        if(!inCheck(b, b.sideToMove)) return 0;
        if(generateLegalMoves(b).empty()){
            return -MATE_SCORE + ply;
        }else{
            return 0;
        }
    }
    key = computeHash(b);
    if(isRepetition(key, b.halfmoveClock)){
        return 0;
    }
    
    if (depth == 0) return quiescence(b, alpha, beta,ply);

    int origAlpha = alpha;
    const TTEntry* entry = tt.probe(key);
    const Move* ttMove = nullptr;
    if (entry) {
        ttMove = &entry->bestMove;
        if (entry->depth >= depth) {
            int ttScore = scoreFromTT(entry->score,ply);
            if (entry->flag == TT_EXACT) return ttScore;
            if (entry->flag == TT_LOWERBOUND) alpha = std::max(alpha, ttScore);
            else if (entry->flag == TT_UPPERBOUND) beta = std::min(beta, ttScore);
            if (alpha >= beta) return ttScore;
        }
    }

    std::vector<Move> moves = generateLegalMoves(b);
    if (moves.empty()) {
        Color us = b.sideToMove;
        return inCheck(b, us) ? (-MATE_SCORE + ply) : 0; // checkmate vs. stalemate
    }

    orderMoves(moves, ttMove);

    int bestScore = -INF_SCORE;
    Move bestMove = moves[0];
    for (const Move& m : moves) {
        history.push_back(key);
        int score = -negamax(b.applyMove(m), depth - 1, -beta, -alpha, ply + 1);
        history.pop_back();
        if (stopped) return bestScore == -INF_SCORE ? evaluate(b) : bestScore;
        if (score > bestScore) { bestScore = score; bestMove = m; }
        if (score > alpha) alpha = score;
        if (alpha >= beta) break; // beta cutoff
    }

    TTFlag flag = (bestScore <= origAlpha) ? TT_UPPERBOUND : (bestScore >= beta) ? TT_LOWERBOUND : TT_EXACT;
    tt.store(key, depth, scoreToTT(bestScore,ply), flag, bestMove);
    return bestScore;
}

SearchResult Search::findBestMove(const Board& root, SearchLimits limits, const std::vector<uint64_t>& gameHistory ,
                                    const std::function<void(const std::string&)>& onInfo) {
    
    startTime = std::chrono::steady_clock::now();
    timeLimitSeconds = limits.maxTimeSeconds;
    stopped = false;
    nodeCount = 0;
    history = gameHistory;
    if(history.empty()){
        history.push_back(computeHash(root));
    }
    SearchResult result;
    std::vector<Move> rootMoves = generateLegalMoves(root);
    if (rootMoves.empty()) return result; // checkmate/stalemate at root — no move to make

    result.bestMove = rootMoves[0]; // guaranteed fallback even if depth 1 somehow gets no further

    for (int depth = 1; depth <= limits.maxDepth; depth++) {
        timeBoundedSearch = (depth > 1); // depth 1 always completes, guaranteeing a legal move
        if (timeBoundedSearch && timeUp()) break;

        const Move* prevBest = (depth > 1) ? &result.bestMove : nullptr;
        orderMoves(rootMoves, prevBest);

        int alpha = -INF_SCORE, beta = INF_SCORE;
        int depthBestScore = -INF_SCORE;
        Move depthBestMove = rootMoves[0];
        bool depthCompleted = true;

        for (const Move& m : rootMoves) {
            int score = -negamax(root.applyMove(m), depth - 1, -beta, -alpha, 1);
            if (stopped && depth > 1) { depthCompleted = false; break; }
            if (score > depthBestScore) { depthBestScore = score; depthBestMove = m; }
            if (score > alpha) alpha = score;
        }

        if (!depthCompleted) break; // discard partial results; keep the previous depth's move

        result.bestMove = depthBestMove;
        result.score = depthBestScore;
        result.depthReached = depth;
        result.nodes = nodeCount;

        if (onInfo) {
            std::ostringstream oss;
            double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - startTime).count();
            uint64_t nps = elapsed > 0 ? static_cast<uint64_t>(nodeCount / elapsed) : 0;
            oss << "info depth " << depth ; 
            if(std::abs(depthBestScore)>MATE_THRESHOLD){
                int piles  = MATE_SCORE - std::abs(depthBestScore) ;
                int mateMoves = (piles + 1)/2;
                if(depthBestScore<0){
                    mateMoves = - mateMoves;
                }
                oss<<" score mate "<<mateMoves;
            }else{
                oss<< " score cp "<< depthBestScore;
            }
            oss<< " nodes " << nodeCount << " nps " << nps
                << " time " << static_cast<int>(elapsed * 1000)
                << " pv " << depthBestMove.toUci();
            onInfo(oss.str());
        }

        // Found a forced mate — no point searching deeper.
        if (std::abs(depthBestScore) > MATE_THRESHOLD) break;
    }
    return result;
}

} // namespace chess
