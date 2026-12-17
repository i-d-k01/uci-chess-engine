# ♟️ Portfolio Chess Engine (C++)

A from-scratch chess engine in modern C++17: full legal move generation
(verified against known perft values), alpha-beta search with quiescence
and a transposition table, a hand-tuned evaluation function, and both a
UCI-protocol interface (for chess GUIs) and a human-friendly interactive
console mode.

## Features

- **Complete rules implementation**: castling (including all legality
  conditions — can't castle through check, out of check, or with a moved
  king/rook), en passant, promotion, the 50-move rule.
- **Verified-correct move generation**: validated with [perft](https://www.chessprogramming.org/Perft)
  — the standard technique for proving a chess move generator is bug-free —
  against known node counts from both the standard starting position and
  the "Kiwipete" stress-test position (which specifically exercises
  castling, en passant, and promotions together).
- **Alpha-beta search** with:
  - Iterative deepening with a time budget
  - Quiescence search (extends capture sequences at the search horizon to
    avoid tactical blunders from stopping mid-exchange)
  - A Zobrist-hashed transposition table to avoid re-searching transposed
    positions
  - MVV-LVA move ordering to make alpha-beta pruning effective
- **Evaluation**: material balance plus piece-square tables, with a simple
  game-phase blend so the king's table shifts from "stay safe" in the
  middlegame to "get active" in the endgame.
- **Two interfaces, one engine core**:
  - `--play` — an interactive terminal game against the engine
  - default (no args) — speaks the [UCI protocol](https://www.chessprogramming.org/UCI),
    so it can be loaded into standard chess GUIs (Arena, CuteChess, a
    lichess-bot bridge, etc.)

## Build

Requires a C++17 compiler (tested with g++ 13).

```bash
make            # builds chess_engine and test_perft
make test       # runs the perft correctness suite
make play       # play a game in the terminal
make uci        # run in UCI mode
```

Or manually:

```bash
g++ -std=c++17 -O2 -Iinclude src/types.cpp src/board.cpp src/movegen.cpp \
    src/perft.cpp src/eval.cpp src/zobrist.cpp src/search.cpp src/main.cpp \
    -o chess_engine
```

## Playing a game

```
$ ./chess_engine --play
=== Portfolio Chess Engine — Interactive Play ===
Enter moves in coordinate notation, e.g. e2e4  (promotion: e7e8q)
Commands: moves | fen | perft N | quit

Play as (w/b)? w

8 r n b q k b n r
7 p p p p p p p p
6 . . . . . . . .
5 . . . . . . . .
4 . . . . . . . .
3 . . . . . . . .
2 P P P P P P P P
1 R N B Q K B N R
  a b c d e f g h
White to move | castling: KQkq

Your move: e2e4
```

## Verifying correctness yourself

```
$ make test
perft(1) = 20 (expected 20) PASS
perft(2) = 400 (expected 400) PASS
perft(3) = 8902 (expected 8902) PASS
perft(4) = 197281 (expected 197281) PASS
perft(5) = 4865609 (expected 4865609) PASS

-- Kiwipete position --
perft(1) = 48 (expected 48) PASS
perft(2) = 2039 (expected 2039) PASS
perft(3) = 97862 (expected 97862) PASS

ALL TESTS PASSED
```

## Architecture

```
include/          Public headers (one per module)
  types.h          Squares, pieces, the Move struct, coordinate<->square conversion
  board.h          Board state (FEN in/out, functional applyMove)
  movegen.h        Pseudo-legal + legal move generation, attack detection
  eval.h           Static position evaluation
  zobrist.h        Position hashing for the transposition table
  tt.h             Transposition table
  search.h         Alpha-beta search with iterative deepening
  perft.h          Move-generator correctness testing

src/               Implementations (mirrors include/) plus:
  main.cpp           UCI protocol handler + interactive play mode
  test_perft.cpp     Standalone correctness test (separate binary)
```

**Design choice worth knowing**: the board uses a simple 8x8 mailbox array
with *functional* move application (`applyMove` returns a new `Board`
rather than mutating in place with a matching "unmake"). This trades some
raw search speed for a much smaller surface area for state-management bugs
— there's no `unmakeMove` to get subtly wrong. A bitboard representation
with incremental make/unmake would be the natural next step for a
performance-focused rewrite; this version optimizes for verifiable
correctness first, which is why perft passes cleanly.

## Known limitations (honest, on purpose)

- No threefold-repetition detection (only the 50-move rule) — a real
  engine needs a position history stack for this, deliberately left out to
  keep the state model simple.
- Search is single-threaded and synchronous — the UCI `stop` command is
  accepted but not actually able to interrupt a search in progress.
- No opening book or endgame tablebases.
- Time management is "check the clock every 1024 nodes," which slightly
  overshoots a requested `movetime` (by single-digit percent) rather than
  predicting and stopping early.

These are documented trade-offs made to keep the codebase readable and the
correctness story airtight, not oversights — and they're good, honest
talking points if asked about them.

## Author & License

Created by **Amaan Moin Khan**. Licensed under the MIT License.

