#include "binary_serializer.h"

#include "../Exceptions/exceptions.h"
#include "../Search/transpositiontable.h"

#include <cstdint>
#include <fstream>

void BinarySerializer::saveTable(
    const std::string& file,
    const TranspositionTable& table)
{
    std::ofstream output(file, std::ios::binary);
    if (!output) {
        throw ChessFileException("Could not open transposition table for writing");
    }

    for (std::size_t index = 0; index < table.numEntries; ++index) {
        const std::uint64_t key =
            table.table[index].key.load(std::memory_order_relaxed);
        const std::uint64_t data =
            table.table[index].data.load(std::memory_order_relaxed);

        output.write(reinterpret_cast<const char*>(&key), sizeof(key));
        output.write(reinterpret_cast<const char*>(&data), sizeof(data));
    }

    if (!output) {
        throw ChessFileException("Could not write transposition table");
    }
}

void BinarySerializer::loadTable(
    const std::string& file,
    TranspositionTable& table)
{
    std::ifstream input(file, std::ios::binary);
    if (!input) {
        throw ChessFileException("Could not open transposition table for reading");
    }

    for (std::size_t index = 0; index < table.numEntries; ++index) {
        std::uint64_t key = 0;
        std::uint64_t data = 0;

        input.read(reinterpret_cast<char*>(&key), sizeof(key));
        input.read(reinterpret_cast<char*>(&data), sizeof(data));
        if (!input) {
            throw ChessFileException("Transposition table file is incomplete");
        }

        table.table[index].key.store(key, std::memory_order_relaxed);
        table.table[index].data.store(data, std::memory_order_relaxed);
    }
}
