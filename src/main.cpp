// main.cpp — UCI protocol front-end + interactive console play mode
//  credit ~e2e4d1e6 dark_hs
// Two ways to use this engine, both driving the same board/movegen/search
// core underneath:
//
//   ./chess_engine            -> UCI mode (for chess GUIs: Arena, CuteChess,
//                                 a lichess-bot bridge, etc. — speaks the
//                                 standard Universal Chess Interface protocol
//                                 over stdin/stdout)
//   ./chess_engine --play     -> a human-friendly interactive console game,
//                                 no GUI required — this is the easiest way
//                                 to demo the engine directly.
#include "board.h"
#include "movegen.h"
#include "search.h"
#include "perft.h"
#include <iostream>
#include <sstream>
#include <optional>
#include <chrono>
#include <algorithm>
#include "zobrist.h"
#include<vector>
using namespace chess;

namespace {

// Finds the fully-specified legal Move matching a UCI coordinate string
// (e.g. "e2e4", "e7e8q"). We can't just construct a Move from the string
// alone — it lacks flags like en passant/castling/capture — so we look it
// up against the actual legal move list instead.
std::optional<Move> parseUciMove(const Board& b, const std::string& str) {
    if (str.size() < 4) return std::nullopt;
    int from = stringToSquare(str.substr(0, 2));
    int to = stringToSquare(str.substr(2, 2));
    PieceType promo = NO_PIECE_TYPE;
    if (str.size() == 5) {
        switch (str[4]) {
            case 'q': promo = QUEEN; break;
            case 'r': promo = ROOK; break;
            case 'b': promo = BISHOP; break;
            case 'n': promo = KNIGHT; break;
            default: break;
        }
    }
    for (const Move& m : generateLegalMoves(b)) {
        if (m.from == from && m.to == to) {
            if (m.isPromotion() && m.promotionType() != promo) continue;
            if (!m.isPromotion() && promo != NO_PIECE_TYPE) continue;
            return m;
        }
    }
    return std::nullopt;
}

std::string gameOverMessage(const Board& b) {
    if (!generateLegalMoves(b).empty()) return "";
    if (inCheck(b, b.sideToMove)) {
        return (b.sideToMove == WHITE) ? "Checkmate — Black wins." : "Checkmate — White wins.";
    }
    return "Stalemate — draw.";
}

// fix here !~~!!!!! 

void uciLoop() {
    Board board = Board::startPosition();
    TranspositionTable tt(64);
    Search search(tt);

    std::vector<uint64_t> positionHistory ;
    positionHistory.push_back(computeHash(board));
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "uci") {
            std::cout << "id name PortfolioChessEngine\n";
            std::cout << "id author Amaan Moin Khan\n";
            std::cout << "uciok\n" << std::flush;
        } else if (cmd == "isready") {
            std::cout << "readyok\n" << std::flush;
        } else if (cmd == "ucinewgame") {
            board = Board::startPosition();
            tt.clear();
            positionHistory.clear();
            positionHistory.push_back(computeHash(board));
        } else if (cmd == "position") {
            std::string sub;
            iss >> sub;
            if (sub == "startpos") {
                board = Board::startPosition();
            } else if (sub == "fen") {
                std::string fen, tok;
                // A FEN string is exactly 6 space-separated fields.
                while(iss >> tok) {
                    if(tok == "moves"){
                        break; 
                    }
                    if (!fen.empty()) fen += " ";
                    fen += tok;
                }
                board = Board::fromFen(fen);
            }
            positionHistory.clear();
            positionHistory.push_back(computeHash(board));
            // Whatever remains on the line (if anything) is "moves <uci> <uci> ...";
            // the "moves" keyword itself is just skipped over.
            std::string tok;
            while (iss >> tok) {
                if (tok == "moves") continue;
                auto mv = parseUciMove(board, tok);
                if (mv) {
                    board = board.applyMove(*mv);
                    positionHistory.push_back(computeHash(board));
                }
            }
        } else if (cmd == "go") {
            SearchLimits limits;
            limits.maxDepth = 64;
            limits.maxTimeSeconds = 5.0;
            std::string tok;
            // adding these new variables :
            int wtime = -1;
            int btime = -1;
            int winc = 0;
            int binc = 0;
            int movetogo = 0;
            bool hasFixedLimit = false;

            while (iss >> tok) {
                if (tok == "depth") { 
                    int d;
                    iss >> d; 
                    limits.maxDepth = d; 
                    limits.maxTimeSeconds = 1e9; 
                    hasFixedLimit = true;
                }
                else if (tok == "movetime") { 
                    int ms; 
                    iss >> ms; 
                    limits.maxTimeSeconds = ms / 1000.0; 
                    hasFixedLimit = true;
                }
                else if(tok == "wtime"){
                    iss>>wtime;
                }
                else if(tok == "btime"){
                    iss>>btime;
                }
                else if(tok == "winc"){
                    iss>>winc;
                }
                else if(tok == "binc"){
                    iss>>binc;
                }
                else if(tok == "movestogo"){
                    iss>>movetogo;
                }
            }
            if(hasFixedLimit == false){
                int myTime = 0;
                int myInc = 0;
                if(board.sideToMove == WHITE){
                    myTime = wtime;
                    myInc = winc;
                }else {
                    myTime = btime;
                    myInc = binc;
                }
                if(myTime >= 0 ){
                        // computng how many mili sec to spend on this move 
                        double M = (movetogo > 0)? movetogo : 30;
                        double budget = (myTime /M) + (0.8* myInc);
                        // cap ing the budget time 
                        if(budget > myTime / 2.0 ){
                            budget = myTime/2.0;
                        }
                        if (budget > myTime - 50){
                            budget = myTime - 50;
                        }
                        // budget = std::min(budget, myTime / 2 ,myTime-50 ) ;

                        if(budget < 10){
                            budget = 10;
                        }
                        limits.maxTimeSeconds =  budget / 1000.0;
                    }   
            }
            //add in definition also 
            SearchResult result = search.findBestMove(board, limits, positionHistory,[](const std::string& s) {
                std::cout << s << "\n" << std::flush;
            });
            std::cout << "bestmove " << (result.bestMove.from >= 0 ? result.bestMove.toUci() : "0000")
                    << "\n" << std::flush;
        } else if (cmd == "quit") {
            break;
        }
        // "stop" is accepted but a no-op: this engine's search is
        // synchronous (single-threaded, blocking) rather than running on a
        // background thread, so there's no in-flight search to interrupt —
        // a documented simplification, not an oversight.
    }
}

void playMode() {
    std::cout << "=== Portfolio Chess Engine — Interactive Play ===\n";
    std::cout << "Enter moves in coordinate notation, e.g. e2e4  (promotion: e7e8q)\n";
    std::cout << "Commands: moves | fen | perft N | quit\n\n";
    std::cout << "Play as (w/b)? ";
    std::string colorChoice;
    std::getline(std::cin, colorChoice);
    Color humanColor = (!colorChoice.empty() && (colorChoice[0] == 'b' || colorChoice[0] == 'B')) ? BLACK : WHITE;
    Board board = Board::startPosition();
    TranspositionTable tt(64);
    Search search(tt);
    std::vector <uint64_t> positionHistory{computeHash(board)};
    while (true) {
        board.print();
        std::string over = gameOverMessage(board);
        if (!over.empty()) { std::cout << over << "\n"; break; }
        if (board.halfmoveClock >= 100) { std::cout << "Draw by 50-move rule.\n"; break; }

        if (board.sideToMove == humanColor) {
            std::cout << "Your move: ";
            std::string input;
            if (!std::getline(std::cin, input)) break;
            if (input == "quit") break;
            if (input == "fen") { std::cout << board.toFen() << "\n"; continue; }
            if (input == "moves") {
                for (auto& m : generateLegalMoves(board)) std::cout << m.toUci() << " ";
                std::cout << "\n";
                continue;
            }
            if (input.rfind("perft", 0) == 0) {
                int d = 3;
                std::istringstream(input.substr(5)) >> d;
                auto t0 = std::chrono::steady_clock::now();
                uint64_t n = perft(board, d);
                double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                std::cout << "perft(" << d << ") = " << n << "  [" << secs << "s]\n";
                continue;
            }
            auto mv = parseUciMove(board, input);
            if (!mv) { std::cout << "Illegal or unrecognized move. Try again.\n"; continue; }
            board = board.applyMove(*mv);
        } else {
            std::cout << "Engine is thinking...\n";
            SearchLimits limits;
            limits.maxDepth = 8;
            limits.maxTimeSeconds = 3.0;
            SearchResult result = search.findBestMove(board, limits, positionHistory);
            std::cout << "Engine plays: " << result.bestMove.toUci()
                      << "  (depth " << result.depthReached
                      << ", score " << result.score << " cp"
                      << ", " << result.nodes << " nodes)\n";
            board = board.applyMove(result.bestMove);
        }
        positionHistory.push_back(computeHash(board));
    }
}

} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--play") {
        playMode();
    } else {
        uciLoop();
    }
    return 0;
}
