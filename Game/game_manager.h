#pragma once

#include "../Board/move.h"
#include "../Board/position.h"

#include <string>
#include <vector>

class Player;

class GameManager {
public:
    GameManager();

    Position& position();
    const Position& position() const;
    const std::vector<Move>& moveHistory() const;

    void reset(const std::string& fen);
    bool playMove(Move move);
    bool playSelectedMove(Player& player);
    bool undoLastMove();

private:
    Position currentPosition;
    std::vector<Move> playedMoves;
};
