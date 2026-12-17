// test_perft.cpp — standalone correctness test, not part of the engine binary
#include "board.h"
#include "perft.h"
#include <iostream>
#include <chrono>

using namespace chess;

int main() {
    Board start = Board::startPosition();

    // Known-correct perft values for the standard starting position
    // (published and cross-verified across many independent engines).
    struct Expected { int depth; uint64_t nodes; };
    Expected known[] = {
        {1, 20}, {2, 400}, {3, 8902}, {4, 197281}, {5, 4865609}
    };

    bool allPassed = true;
    for (auto& e : known) {
        auto t0 = std::chrono::steady_clock::now();
        uint64_t got = perft(start, e.depth);
        auto t1 = std::chrono::steady_clock::now();
        double secs = std::chrono::duration<double>(t1 - t0).count();
        bool pass = (got == e.nodes);
        allPassed &= pass;
        std::cout << "perft(" << e.depth << ") = " << got
                  << " (expected " << e.nodes << ") "
                  << (pass ? "PASS" : "FAIL")
                  << "  [" << secs << "s]\n";
    }

    // A second well-known test position ("Kiwipete") that specifically
    // stresses castling, en passant, and promotions together — a classic
    // move-generator bug magnet that the starting position alone won't catch.
    Board kiwipete = Board::fromFen(
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
    struct KExpected { int depth; uint64_t nodes; };
    KExpected kknown[] = { {1, 48}, {2, 2039}, {3, 97862} };
    std::cout << "\n-- Kiwipete position --\n";
    for (auto& e : kknown) {
        uint64_t got = perft(kiwipete, e.depth);
        bool pass = (got == e.nodes);
        allPassed &= pass;
        std::cout << "perft(" << e.depth << ") = " << got
                  << " (expected " << e.nodes << ") " << (pass ? "PASS" : "FAIL") << "\n";
    }

    std::cout << "\n" << (allPassed ? "ALL TESTS PASSED" : "SOME TESTS FAILED") << "\n";
    return allPassed ? 0 : 1;
}
