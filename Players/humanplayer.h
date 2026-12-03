#pragma once

#include "player.h"

class HumanPlayer final : public Player {
public:
    bool getSelectedMove(Position& position, Move& move) override;
    void submitMove(Move move);

private:
    Move selectedMove = 0;
    bool hasSelectedMove = false;
};
