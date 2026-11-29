#include "transpositiontable.h"

TranspositionTable::TranspositionTable(size_t mb_size ){

    size_t bytes = mb_size *1024*1024;

    // Calculate how many 16-byte entries fit
    TranspositionTable::numEntries = bytes / sizeof(TTEntry);

    TranspositionTable::table = new TTEntry[TranspositionTable::numEntries];
}

TranspositionTable::~TranspositionTable() {
    delete[] table;
}

void TranspositionTable::clear() {
    for (size_t i = 0; i < numEntries; ++i) {
        table[i].key.store(0, std::memory_order_relaxed);
        table[i].data.store(0, std::memory_order_relaxed);
    }
}

uint64_t TranspositionTable::packData(Move m, int score, int depth, TTFlag flag) const {
    uint64_t data = 0;

    // Move: 32 bits
    data |= (static_cast<uint64_t>(m) & 0xFFFFFFFF);
    
    // Score: 16 bits (Cast to int16_t first to preserve negative signs)
    data |= (static_cast<uint64_t>(static_cast<uint16_t>(static_cast<int16_t>(score))) << 32);
    
    // Depth: 8 bits
    data |= (static_cast<uint64_t>(depth & 0xFF) << 48);
    
    // Flag: 8 bits
    data |= (static_cast<uint64_t>(flag & 0xFF) << 56);

    return data;
}

void TranspositionTable::unpackData(uint64_t data, Move& m, int& score, int& depth, TTFlag& flag) const {
    m  = static_cast<uint32_t>(data & 0xFFFFFFFF);
    score = static_cast<int16_t>((data >> 32) & 0xFFFF);
    depth = static_cast<int>((data >> 48) & 0xFF);
    flag  = static_cast<TTFlag>((data >> 56) & 0xFF);
}

void TranspositionTable::store(uint64_t hash, Move m, int score, int depth, TTFlag flag) {
    size_t index =  hash % numEntries;

    uint64_t packed = packData(m,score,depth,flag);

    table[index].data.store(packed, std::memory_order_relaxed);
    table[index].key.store(hash ^ packed, std::memory_order_relaxed);

}

bool TranspositionTable::probe(uint64_t hash, Move& out_move, int& out_score, int& out_depth, TTFlag& out_flag) const {
    size_t index = hash % numEntries;
    
    uint64_t stored_key  = table[index].key.load(std::memory_order_relaxed);
    uint64_t stored_data = table[index].data.load(std::memory_order_relaxed);
    
    // The XOR verification
    if ((stored_key ^ stored_data) != hash) {
        return false; // Miss (either empty, collision, or corrupted by another thread)
    }
    
    unpackData(stored_data, out_move, out_score, out_depth, out_flag);
    
    return true;
}