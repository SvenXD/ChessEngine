#pragma once
#include "../Utils/types.h"
#include "../Board/position.h"
#include "../Utils/bit_utils.h"

namespace Zobrist{
    inline static uint64_t boardHash[12][64];
    inline static uint64_t castlingHash[16];
    inline static uint64_t enPasantHash[8];
    inline static uint64_t sideToMoveHash;

    void generateSeeds();
    uint64_t createHash(const Position& pos);
}