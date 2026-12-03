#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include "../Board/move.h"

class BinarySerializer;

enum TTFlag : uint8_t {
    TT_NONE  = 0,
    TT_EXACT = 1,
    TT_LOWER = 2,
    TT_UPPER = 3
};

struct TTEntry{
    std::atomic<uint64_t> key {0};
    std::atomic<uint64_t> data {0};
};

class TranspositionTable{
    private:
    friend class BinarySerializer;

    TTEntry* table;
    size_t numEntries;

    uint64_t packData(Move m, int score, int depth, TTFlag flag) const;
    void unpackData(uint64_t data, Move& m, int& score, int& depth, TTFlag& flag) const;

    public:

    TranspositionTable(size_t mb_size );
    ~TranspositionTable();

    // *By adding delete we forbidd it from them to ever generate
    TranspositionTable(const TranspositionTable&) = delete;
    TranspositionTable& operator=(const TranspositionTable&) = delete;

    void clear();

    void store(uint64_t hash, Move move, int score, int depth, TTFlag flag);
    bool probe(uint64_t hash, Move& out_move, int& out_score, int& out_depth, TTFlag& out_flag) const;
};