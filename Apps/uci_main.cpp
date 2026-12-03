#include "../Board/zobrist.h"
#include "../Exceptions/exceptions.h"
#include "../Search/final_rebuilt.h"
#include "../UCI/uci.h"

#include <iostream>

int main()
{
    Zobrist::generateSeeds();
    try {
        loadTranspositionTable("transposition_table.bin");
    } catch (const ChessFileException& error) {
        std::cerr << "Starting with an empty transposition table: "
                  << error.what() << '\n';
    }

    uci_loop();

    try {
        saveTranspositionTable("transposition_table.bin");
    } catch (const ChessFileException& error) {
        std::cerr << "Could not save transposition table: "
                  << error.what() << '\n';
        return 1;
    }
    return 0;
}
