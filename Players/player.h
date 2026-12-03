#pragma once

#include "../Board/move.h"
#include "../Board/position.h"

class Player {
public:
    virtual ~Player() {}
    virtual bool getSelectedMove(Position& position, Move& move) = 0;
};
