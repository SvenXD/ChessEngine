#pragma once
#include "../Utils/types.h"
#include "../Board/position.h"
#include "../Utils/bit_utils.h"

namespace Zobrist{
    extern uint64_t boardHash[12][64];
    extern uint64_t castlingHash[16];
    extern uint64_t enPasantHash[8];
    extern uint64_t sideToMoveHash;

    void generateSeeds();
    uint64_t createHash(const Position& pos);
}