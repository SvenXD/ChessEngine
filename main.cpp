#include "Attacks/precomputed.h"
#include "Board/zobrist.h"
#include "Exceptions/exceptions.h"
#include "Search/final_rebuilt.h"

#include "Gui/ui.h"
#include "Gui/screens.h"

#include <iostream>

enum class Screen {
     Menu,
     Local, 
     Lichess };

int main() {
    init_attack_tables();
    Zobrist::generateSeeds();
    try {
        loadTranspositionTable("transposition_table.bin");
    } catch (const ChessFileException& error) {
        std::cerr << "Starting with an empty transposition table: "
                  << error.what() << '\n';
    }

    InitWindow(1100, 800, "Chess engine");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    Screen screen = Screen::Menu;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(Color{ 30, 30, 30, 255 }); //Bluish background

        switch (screen) {
            case Screen::Menu: {
                
                DrawText("Chess engine", 550 - MeasureText("Chess engine", 60) / 2, 180, 60, RAYWHITE);

                if (uiButton(Rectangle{ 400, 340, 300, 60 }, "Local play")) {
                    localInit();
                    screen = Screen::Local;
                }
                if (uiButton(Rectangle{ 400, 430, 300, 60 }, "Lichess")) {
                    screen = Screen::Lichess;
                }
                break;
            }
            case Screen::Local:
                if (!localFrame()) {
                    localClose();
                    screen = Screen::Menu;
                }
                break;
            case Screen::Lichess:
                if (!lichessFrame()) {
                    screen = Screen::Menu;
                }
                break;
        }

        EndDrawing();
    }

    if (screen == Screen::Local) {
        localClose();
    }
    
    CloseWindow();
    try {
        saveTranspositionTable("transposition_table.bin");
    } catch (const ChessFileException& error) {
        std::cerr << "Could not save transposition table: "
                  << error.what() << '\n';
        return 1;
    }
    return 0;
}

/*

    ____                             
   / __ \____  ____ ___  ____ _____ 
  / /_/ / __ \/ __ `__ \/ __ `/ __ \
 / _, _/ /_/ / / / / / / /_/ / / / /
/_/ |_|\____/_/ /_/ /_/\__,_/_/ /_/ 



*/