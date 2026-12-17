CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Iinclude

ENGINE_SRCS := src/types.cpp src/board.cpp src/movegen.cpp src/perft.cpp \
               src/eval.cpp src/zobrist.cpp src/search.cpp src/main.cpp
TEST_SRCS   := src/types.cpp src/board.cpp src/movegen.cpp src/perft.cpp src/test_perft.cpp

.PHONY: all clean test play uci

all: chess_engine test_perft

chess_engine: $(ENGINE_SRCS) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(ENGINE_SRCS) -o chess_engine

test_perft: $(TEST_SRCS) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(TEST_SRCS) -o test_perft

# Run the perft correctness suite (move generator validation).
test: test_perft
	./test_perft

# Play a game against the engine in the terminal.
play: chess_engine
	./chess_engine --play

# Run the engine in UCI mode (for chess GUIs).
uci: chess_engine
	./chess_engine

clean:
	rm -f chess_engine test_perft
