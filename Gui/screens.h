#pragma once

// Each screen draws inside the BeginDrawing/EndDrawing of main.
// The *Frame() functions return false when the user wants to go back to the menu.

void localInit();   // reset the game + load textures
bool localFrame();
void localClose();  // unload textures

bool lichessFrame();
