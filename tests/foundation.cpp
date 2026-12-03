#include "../Board/move.h"
#include "../Game/game_manager.h"
#include "../Players/human_player.h"
#include "../Utils/fixed_list.h"

#include <sstream>
#include <string>

int main()
{
    FixedList<int, 2> values;
    if (values.capacity() != 2 || !values.empty()) {
        return 1;
    }
    if (!values.pushBack(4) || !values.pushBack(9)) {
        return 2;
    }
    if (values.size() != 2 || values[0] != 4 || values[1] != 9 ||
        values.pushBack(12)) {
        return 3;
    }
    values.clear();
    if (!values.empty() || values.size() != 0) {
        return 4;
    }

    HumanPlayer humanPlayer;
    Move submittedMove = 0;
    Position humanPosition;
    if (humanPlayer.getSelectedMove(humanPosition, submittedMove)) {
        return 5;
    }
    humanPlayer.submitMove(make_move(SQ_E2, SQ_E4, FLAG_DOUBLE));
    if (!humanPlayer.getSelectedMove(humanPosition, submittedMove) ||
        submittedMove != make_move(SQ_E2, SQ_E4, FLAG_DOUBLE)) {
        return 6;
    }

    GameManager game;
    const Position initial = game.position();
    if (initial[SQ_E2] != W_PAWN || initial[SQ_E4] != PIECE_NONE) {
        return 7;
    }

    std::ostringstream boardText;
    boardText << initial;
    if (boardText.str().find("8 r n b q k b n r") == std::string::npos) {
        return 8;
    }

    const Move e2e4 = make_move(SQ_E2, SQ_E4, FLAG_DOUBLE);
    if (!game.playMove(e2e4) || game.moveHistory().size() != 1 ||
        game.position().side_to_move != BLACK) {
        return 9;
    }

    if (game.playMove(e2e4)) {
        return 10;
    }
    if (!game.undoLastMove() || !game.moveHistory().empty()) {
        return 11;
    }

    const Position& restored = game.position();
    if (restored != initial) {
        return 12;
    }

    return 0;
}
