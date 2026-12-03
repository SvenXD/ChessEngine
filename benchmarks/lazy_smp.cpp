#include "../Attacks/precomputed.h"
#include "../Board/position.h"
#include "../Search/new_search.h"
#include "../Search/zobrist.h"

#include <chrono>
#include <cstdlib>
#include <iostream>

int main(int argc, char* argv[])
{
    int depth = 6;
    if (argc > 2) {
        std::cerr << "Usage: lazy_smp_benchmark [depth]\n";
        return EXIT_FAILURE;
    }
    if (argc == 2) {
        char* end = nullptr;
        long parsed = std::strtol(argv[1], &end, 10);
        if (end == argv[1] || *end != '\0' || parsed < 1 || parsed > 64) {
            std::cerr << "Depth must be an integer from 1 to 64.\n";
            return EXIT_FAILURE;
        }
        depth = static_cast<int>(parsed);
    }

    init_attack_tables();
    Zobrist::generateSeeds();

    const char startPosition[] =
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    const int threadCounts[] = { 1, 2, 4 };

    std::cout << "threads,depth,milliseconds,bestmove\n";
        for (int threadCount : threadCounts) {
        Position position;
            parse_fen(position, startPosition);
        const auto start = std::chrono::steady_clock::now();
            const Move bestMove = searchBestMove(position, depth, threadCount);
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start);

            std::cout << threadCount << ',' << depth << ',' << elapsed.count()
                      << ',' << move_to_string(bestMove) << '\n';
    }
    return EXIT_SUCCESS;
}
