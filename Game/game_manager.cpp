#include "game_manager.h"

#include "../MakeMove/makemove.h"
#include "../MoveGen/movegen.h"

namespace {

const char startPosition[] =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

}

GameManager::GameManager()
{
    reset(startPosition);
}

const Position& GameManager::position() const
{
    return currentPosition;
}

const std::vector<Move>& GameManager::moveHistory() const
{
    return playedMoves;
}

void GameManager::reset(const std::string& fen)
{
    parse_fen(currentPosition, fen);
    playedMoves.clear();
}

bool GameManager::playMove(Move move)
{
    std::vector<Move> candidates;
    generate_moves(currentPosition, candidates);
    bool generated = false;
    for (Move candidate : candidates) {
        if (candidate == move) {
            generated = true;
            break;
        }
    }
    if (!generated) {
        return false;
    }

    Position next = currentPosition;
    make_move(next, move);
    Side movingSide = static_cast<Side>(1 - next.side_to_move);
    if (in_check(next, movingSide)) {
        return false;
    }

    make_move(currentPosition, move);
    playedMoves.push_back(move);
    return true;
}

bool GameManager::undoLastMove()
{
    if (playedMoves.empty()) {
        return false;
    }

    unmake_move(currentPosition, playedMoves.back());
    playedMoves.pop_back();
    return true;
}
