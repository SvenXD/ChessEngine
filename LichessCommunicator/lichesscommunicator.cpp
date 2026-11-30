#include "lichesscommunicator.h"
#include "../Exceptions/exceptions.h"
#include "../Board/position.h"
#include "../Board/move.h"
#include "../UCI/uci.h"
#include "../Search/final_rebuilt.h"
#include <iostream>

LichessCommunicator::LichessCommunicator(std::string t, std::string botN){
    token = t;
    botName = botN;
    if(token.empty()){
        throw ChessAPIException("Token API cannot be empty");
    }
}   

std::string LichessCommunicator::getJsonValue(const std::string& json, const std::string& key, size_t startPos) const {
    std::string quotedKey = "\"" + key + "\"";
    size_t keyPos = json.find(quotedKey, startPos);
    if (keyPos == std::string::npos) {
        return "";
    }

    size_t colonPos = json.find(':', keyPos + quotedKey.size());
    if (colonPos == std::string::npos) {
        return "";
    }

    size_t pos = colonPos + 1;
    while (pos < json.size() && std::isspace(static_cast<unsigned char>(json[pos]))) {
        ++pos;
    }

    if (pos >= json.size()) {
        return "";
    }

    if (json[pos] == '"') {
        size_t endQuote = json.find('"', pos + 1);
        if (endQuote == std::string::npos) {
            return "";
        }
        return json.substr(pos + 1, endQuote - pos - 1);
    }

    size_t valEnd = json.find_first_of(",}\r\n", pos);
    if (valEnd == std::string::npos) {
        return json.substr(pos);
    }

    std::string val = json.substr(pos, valEnd - pos);
    while (!val.empty() && std::isspace(static_cast<unsigned char>(val.back()))) {
        val.pop_back();
    }
    return val;
}

std::string LichessCommunicator::sendRequest(const std::string& endpoint, bool post, bool stream) {    
    std::string flags = (stream ? "-sN" : "-fsS");

    if(post){
        flags += " -X POST";
    }

    std::string command = "curl " + flags + " \"https://lichess.org/api/" + endpoint 
                            + "\" -H \"Authorization: Bearer " + token + "\"";

    //FILE* is just a memory address (a 64-bit number like 0x000001A4B2C04810) pointing to where Windows stored that stream's manager struct in your program's RAM.
    FILE* pipe = _popen(command.c_str(), "r");

    std::string output;
    char buffer[1028];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        output += buffer;
    }

    int exitCode = _pclose(pipe);

    if (exitCode != 0) {
        throw ChessAPIException("Lichess request failed on '" + endpoint + " (exit code " + std::to_string(exitCode) + ").");
    }

    return output;
}

void LichessCommunicator::acceptChallenge(const std::string& challengeId){
    if(challengeId.empty()){
        throw ChessAPIException("Challenge ID cannot be empty");
    }

    sendRequest("challenge/" + challengeId + "/accept" ,true,false);
}

void LichessCommunicator::sendMove(const std::string& gameId, const std::string& uciMove){
    if(gameId.size() != 8){
        throw ChessAPIException("Incorrect or invalid gameId, remember to ONLY use the ID \n e.g: https://lichess.org/game/SEgQstcf, SEgQstcf is the ID");
    }

    if(uciMove.empty()){
        throw ChessAPIException("An empty move was attempted to be sent");
    }
    sendRequest("bot/game/" + gameId + "/move/" + uciMove, true, false);
}

std::string LichessCommunicator::streamGame(const std::string& gameId) {
    if (gameId.size() != 8) {
        throw ChessAPIException("Incorrect or invalid gameId, remember to ONLY use the ID \n e.g: https://lichess.org/game/SEgQstcf, SEgQstcf is the ID");
    }

    
    std::string command = "curl -sN "
        "\"https://lichess.org/api/bot/game/stream/" + gameId + "\" "
        "-H \"Authorization: Bearer " + token + "\"";

    FILE* pipe = _popen(command.c_str(), "r");
    if (!pipe) {
        throw ChessAPIException("Could not start game stream for " + gameId);
    }

    Position pos;
    char buffer[4096];
    bool colorKnown = false;
    Side myColor = WHITE;

    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        std::string line(buffer);

        if (!colorKnown) {
            size_t w = line.find("\"white\"");
            size_t b = line.find("\"black\"");
            if (w != std::string::npos && b != std::string::npos) {
                std::string wid = getJsonValue(line, "id", w);
                std::string bid = getJsonValue(line, "id", b);

                if (wid == botName){
                    myColor = WHITE;
                }    
                else if (bid == botName){
                    myColor = BLACK;
                }   
                else {
                    std::cerr << "Error: Your account is not in this game\n";
                    break;
                }

                colorKnown = true;
                std::cout << "Playing as "
                          << (myColor == WHITE ? "White" : "Black") << "\n";
            }
        }

        if (colorKnown && line.find("\"moves\"") != std::string::npos) {
            std::string moves = getJsonValue(line, "moves");
            parse_position("position startpos moves " + moves, pos);

            if (pos.side_to_move == myColor) {
                Move best = parallelSearch(pos, 6, 4);
                if (best == 0) {
                    std::cerr << "No legal move found.\n";
                    continue;
                }

                std::string mv = move_to_string(best);
                std::cout << "Playing: " << mv << "\n";
                sendMove(gameId, mv);
            }
        }
    }

    int exitCode = _pclose(pipe);
    if (exitCode != 0) {
        throw ChessAPIException(
            "Game stream for " + gameId + " ended with exit code " +
            std::to_string(exitCode));
    }

    return "";
}