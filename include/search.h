// search.h — Alpha-beta search with iterative deepening
#pragma once
#include "board.h"
#include "tt.h"
#include <chrono>
#include <functional>
#include<vector>
namespace chess {

struct SearchLimits {
    int maxDepth = 8;
    double maxTimeSeconds = 5.0;
};

struct SearchResult {
    Move bestMove;
    int score = 0;
    int depthReached = 0;
    uint64_t nodes = 0;
};

class Search {
public:
    explicit Search(TranspositionTable& tt) : tt(tt) {}

    // Runs iterative deepening from depth 1 up to limits.maxDepth (or until
    // limits.maxTimeSeconds elapses), returning the best move found by the
    // deepest FULLY COMPLETED iteration. Depth 1 always runs to completion
    // regardless of the time budget, guaranteeing a legal move is always
    // returned as long as one exists.
    //
    // If `onInfo` is set, it is called after each completed depth with a
    // UCI-style "info ..." string — used by the UCI front-end to report
    // search progress to a GUI.
    SearchResult findBestMove(const Board& root, SearchLimits limits, const std::vector<uint64_t>& gameHistory = {} ,
                            const std::function<void(const std::string&)>& onInfo = nullptr);

private:
    std::vector<uint64_t> history;
    bool isRepetition(uint64_t key, int halfmoveClock) const;
    TranspositionTable& tt;
    std::chrono::steady_clock::time_point startTime;
    double timeLimitSeconds = 0;
    bool timeBoundedSearch = true; // false while completing the mandatory depth-1 search
    bool stopped = false;
    uint64_t nodeCount = 0;

    bool timeUp();
    int negamax(const Board& b, int depth, int alpha, int beta, int ply);
    int quiescence(const Board& b, int alpha, int beta , int ply);
    void orderMoves(std::vector<Move>& moves, const Move* ttMove) const;
};

} // namespace chess
