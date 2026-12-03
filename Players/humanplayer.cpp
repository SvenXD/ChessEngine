#include "humanplayer.h"

bool HumanPlayer::getSelectedMove(Position&, Move& move)
{
    if (!hasSelectedMove) {
        move = 0;
        return false;
    }

    move = selectedMove;
    hasSelectedMove = false;
    return true;
}

void HumanPlayer::submitMove(Move move)
{
    selectedMove = move;
    hasSelectedMove = move != 0;
}
