#pragma once

#include "../Board/move.h"
#include "../Board/position.h"

#include <string>
#include <vector>

class GameManager {
public:
    GameManager();

    const Position& position() const;
    const std::vector<Move>& moveHistory() const;

    void reset(const std::string& fen);
    bool playMove(Move move);
    bool undoLastMove();

private:
    Position currentPosition;
    std::vector<Move> playedMoves;
};
