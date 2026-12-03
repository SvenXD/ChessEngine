#include "../Attacks/precomputed.h"
#include "../Board/position.h"
#include "../Search/final_rebuilt.h"
#include "../Board/zobrist.h"
#include "../Search/transpositiontable.h"

#include <chrono>
#include <cstdlib>
#include <iostream>

int main(){
    int depth = 3;

    init_attack_tables();
    Zobrist::generateSeeds();

    int threadCounts[] = { 1, 2, 4 };

    std::cout << "threads,depth,nanoseconds,bestmove\n";
    for (int threadCount : threadCounts) {
        Position position;
        parse_fen(position, "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
        const auto start = std::chrono::steady_clock::now();
        clearTranspositionTable();
        const Move bestMove = parallelSearch(position, depth, threadCount);
        const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start);

        std::cout << threadCount << ',' << depth << ',' << elapsed.count() << ',' << move_to_string(bestMove) << '\n';
    }
    return 0;
}
