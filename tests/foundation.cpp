#include "../Board/move.h"
#include "../Exceptions/exceptions.h"
#include "../Game/game_manager.h"
#include "../MakeMove/makemove.h"
#include "../Players/humanplayer.h"
#include "../Search/transpositiontable.h"
#include "../Serialization/binary_serializer.h"
#include "../Utils/fixed_list.h"

#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <sstream>
#include <string>

int main()
{
    FixedList<int, 2> values;
    if (values.capacity() != 2 || !values.empty()) {
        return 1;
    }
    values.pushBack(4);
    values.pushBack(9);
    if (values.size() != 2 || values[0] != 4 || values[1] != 9) {
        return 2;
    }
    bool fullListThrew = false;
    try {
        values.pushBack(12);
    } catch (const std::length_error&) {
        fullListThrew = true;
    }
    if (!fullListThrew || values.size() != 2) {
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
    const Move e2e4 = make_move(SQ_E2, SQ_E4, FLAG_DOUBLE);
    humanPlayer.submitMove(e2e4);
    if (!humanPlayer.getSelectedMove(humanPosition, submittedMove) ||
        submittedMove != e2e4) {
        return 6;
    }

    GameManager game;
    const Position initial = game.position();
    if (initial[SQ_E2] != W_PAWN || initial[SQ_E4] != PIECE_NONE) {
        return 7;
    }
    if (initial != game.position()) {
        return 8;
    }
    Position otherSide = initial;
    otherSide.side_to_move = BLACK;
    if (initial == otherSide) {
        return 9;
    }
    Position differentClock = initial;
    differentClock.halfmove = 20;
    if (initial != differentClock) {
        return 10;
    }

    std::ostringstream boardText;
    boardText << initial;
    if (boardText.str().find("8 r n b q k b n r") == std::string::npos) {
        return 11;
    }

    humanPlayer.submitMove(e2e4);
    if (!game.playSelectedMove(humanPlayer) ||
        game.moveHistory().size() != 1 ||
        game.position().side_to_move != BLACK) {
        return 12;
    }
    Position expectedAfterWhiteMove = initial;
    make_move(expectedAfterWhiteMove, e2e4);
    if (game.position() != expectedAfterWhiteMove) {
        return 13;
    }

    const Move e7e5 = make_move(SQ_E7, SQ_E5, FLAG_DOUBLE);
    if (!game.playMove(e7e5) || game.moveHistory().size() != 2) {
        return 14;
    }
    if (game.playMove(e2e4)) {
        return 15;
    }
    if (!game.undoLastMove() || !game.undoLastMove() ||
        game.position() != initial) {
        return 16;
    }

    const std::string tablePath = "foundation_transposition_table.bin";
    TranspositionTable table(1);
    const std::uint64_t hash = 0x123456789ABCDEF0ULL;
    const Move savedMove = make_move(SQ_E2, SQ_E4, FLAG_DOUBLE);
    table.store(hash, savedMove, 42, 7, TT_EXACT);
    BinarySerializer::saveTable(tablePath, table);

    table.clear();
    Move loadedMove = 0;
    int loadedScore = 0;
    int loadedDepth = 0;
    TTFlag loadedFlag = TT_NONE;
    if (table.probe(hash, loadedMove, loadedScore, loadedDepth, loadedFlag)) {
        std::remove(tablePath.c_str());
        return 17;
    }
    BinarySerializer::loadTable(tablePath, table);
    if (!table.probe(hash, loadedMove, loadedScore, loadedDepth, loadedFlag) ||
        loadedMove != savedMove || loadedScore != 42 ||
        loadedDepth != 7 || loadedFlag != TT_EXACT) {
        std::remove(tablePath.c_str());
        return 18;
    }
    std::remove(tablePath.c_str());

    const std::string invalidPath = "foundation_invalid_table.bin";
    {
        std::ofstream invalidFile(invalidPath, std::ios::binary);
        invalidFile << "invalid";
    }
    bool invalidFileThrew = false;
    try {
        BinarySerializer::loadTable(invalidPath, table);
    } catch (const ChessFileException&) {
        invalidFileThrew = true;
    }
    std::remove(invalidPath.c_str());
    if (!invalidFileThrew ||
        !table.probe(hash, loadedMove, loadedScore, loadedDepth, loadedFlag)) {
        return 19;
    }

    return 0;
}
