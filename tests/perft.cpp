#include "../Attacks/precomputed.h"
#include "../Board/position.h"
#include "../MakeMove/makemove.h"
#include "../MoveGen/movegen.h"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace {

const char startPosition[] =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
const std::uint64_t expectedNodes[] = {
    0, 20, 400, 8902, 197281, 4865609, 119060324
};

std::uint64_t perft(Position& position, int depth)
{
    if (depth == 0) {
        return 1;
    }

    FixedList<Move, 256> moves;
    generateMoves(position, moves);

    std::uint64_t nodes = 0;
    for (Move move : moves) {
        make_move(position, move);
        Side movingSide = static_cast<Side>(1 - position.side_to_move);
        if (!in_check(position, movingSide)) {
            nodes += perft(position, depth - 1);
        }
        unmake_move(position, move);
    }
    return nodes;
}

}

int main(int argc, char* argv[])
{
    int maxDepth = 6;
    if (argc > 2) {
        std::cerr << "Usage: perft [max-depth (1-6)]\n";
        return EXIT_FAILURE;
    }
    if (argc == 2) {
        char* end = nullptr;
        long parsed = std::strtol(argv[1], &end, 10);
        if (end == argv[1] || *end != '\0' || parsed < 1 || parsed > 6) {
            std::cerr << "Usage: perft [max-depth (1-6)]\n";
            return EXIT_FAILURE;
        }
        maxDepth = static_cast<int>(parsed);
    }

    init_attack_tables();
    Position position;
    parse_fen(position, startPosition);

    for (int depth = 1; depth <= maxDepth; ++depth) {
        const std::uint64_t nodes = perft(position, depth);
        std::cout << "Depth " << depth << ": " << nodes << " nodes\n";
        if (nodes != expectedNodes[depth]) {
            std::cerr << "Expected " << expectedNodes[depth]
                      << " nodes at depth " << depth << '\n';
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
