#pragma once

#include "../Utils/fixed_list.h"
#include "../Board/position.h"
#include "../Board/move.h"

void generateMoves(const Position& position, FixedList<Move, 256>& moves);