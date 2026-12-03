#include "GUI/ui.h"
#include "LichessCommunicator/lichesscommunicator.h"
#include "Exceptions/exceptions.h"

#include <string>

namespace {

const std::string BOT_NAME = "sven_bot";

std::string token;
std::string gameId;
std::string status = "Enter your API key and the game ID";
bool tokenActive = false;
bool idActive = false;

void acceptChallenge() {
    try {
        LichessCommunicator communicator(token, BOT_NAME);
        communicator.acceptChallenge(gameId);
        status = "Challenge " + gameId + " accepted";
    } catch (const ChessAPIException& error) {
        status = std::string("Error: ") + error.what();
    }
}

void streamGame() {

    try {
        LichessCommunicator communicator(token, BOT_NAME);
        communicator.streamGame(gameId);
        status = "Game finished";
    } catch (const ChessAPIException& error) {
        status = std::string("Error: ") + error.what();
    } catch (...) {
        status = "Unknown error while streaming";
    }
}

}

bool lichessFrame() {
    if (IsKeyPressed(KEY_ESCAPE)) {
        return false;
    }

    const char* title = "Lichess API";
    DrawText(title, 550 - MeasureText(title, 40) / 2, 100, 40, RAYWHITE);

    DrawText("API key", 300, 190, 20, LIGHTGRAY);
    uiTextInput(Rectangle{ 300, 220, 500, 45 }, token, tokenActive);

    DrawText("Game ID (same as the challenge ID)", 300, 310, 20, LIGHTGRAY);
    uiTextInput(Rectangle{ 300, 340, 500, 45 }, gameId, idActive);

    if (uiButton(Rectangle{ 300, 430, 240, 50 }, "Accept")) acceptChallenge();
    if (uiButton(Rectangle{ 560, 430, 240, 50 }, "Stream")) streamGame();

    DrawText(status.c_str(), 300, 520, 20, GOLD);
    DrawText("ESC: back to menu", 20, 770, 18, GRAY);
    return true;
}
