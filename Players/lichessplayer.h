#pragma once

#include "player.h"
#include "../LichessCommunicator/lichesscommunicator.h"

#include <string>

class LichessPlayer : public Player {
public:
    LichessPlayer(const std::string& token, const std::string& botName);

    bool getSelectedMove(Position& position, Move& move) override;
    void acceptChallenge(const std::string& challengeId);
    void sendMove(const std::string& gameId, Move move);
    std::string streamGame(const std::string& gameId);

private:
    LichessCommunicator communicator;
};
