#pragma once

#include <string>

class TranspositionTable;

class BinarySerializer {
public:
    static void saveTable(
        const std::string& file,
        const TranspositionTable& table);
    static void loadTable(
        const std::string& file,
        TranspositionTable& table);
};
