#include "lichessplayer.h"

#include "../Exceptions/exceptions.h"
#include "../Search/final_rebuilt.h"

LichessPlayer::LichessPlayer(
    const std::string& token,
    const std::string& botName)
    : communicator(token, botName)
{
}

bool LichessPlayer::getSelectedMove(Position& position, Move& move)
{
    move = parallelSearch(position, 6, 4);
    return move != 0;
}

void LichessPlayer::acceptChallenge(const std::string& challengeId)
{
    communicator.acceptChallenge(challengeId);
}

void LichessPlayer::sendMove(const std::string& gameId, Move move)
{
    if (move == 0) {
        throw ChessAPIException("Cannot send an empty chess move");
    }

    communicator.sendMove(gameId, move_to_string(move));
}

std::string LichessPlayer::streamGame(const std::string& gameId)
{
    return communicator.streamGame(gameId);
}
