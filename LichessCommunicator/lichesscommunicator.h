#pragma once
#include <string>

class LichessCommunicator{

    private:
    std::string token;
    std::string botName;
    std::string sendRequest(const std::string& endpoint, bool post = false, bool stream = false);
    std::string getJsonValue(const std::string& json, const std::string& key, size_t startPos = 0) const;
    public:
    LichessCommunicator(std::string t, std::string botN);

    void acceptChallenge(const std::string& challengeId);
    void sendMove(const std::string& gameId, const std::string& uciMove);
    std::string streamGame(const std::string& gameId);

};