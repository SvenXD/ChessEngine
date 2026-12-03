#pragma once

#include <raylib.h>
// raylib defines WHITE/BLACK as macros, which clash with the engines Side enum
#undef WHITE
#undef BLACK

#include <string>

constexpr Color RL_WHITE = { 255, 255, 255, 255 };

// Returns true on the frame the button is clicked.
inline bool uiButton(Rectangle r, const char* label, bool enabled = true) {
    bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), r);

    Color bg = !enabled ? Color{ 60, 60, 60, 255 }
             : hover    ? Color{ 90, 130, 200, 255 }
                        : Color{ 70, 100, 160, 255 };


    DrawRectangleRec(r, bg);

    int tw = MeasureText(label, 22);
    DrawText(label, (int)(r.x + (r.width - tw) / 2), (int)(r.y + (r.height - 22) / 2), 22, enabled ? RAYWHITE : GRAY);

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

inline void uiTextInput(Rectangle r, std::string& text, bool& active) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        active = CheckCollisionPointRec(GetMousePosition(), r);
    }

    if (active) {
        int c;
        while ((c = GetCharPressed()) > 0) {
            if (c >= 32 && c <= 126){
                text += static_cast<char>(c);
            } 
        }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !text.empty()) {
            text.pop_back();
        }
        if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_V)) {
            const char* clip = GetClipboardText();
            if (clip) {
                for (const char* p = clip; *p; ++p) {
                    if (*p >= 33 && *p <= 126) text += *p; // skips spaces/newlines
                }
            }
        }
    }

    DrawRectangleRec(r, Color{ 25, 25, 25, 255 });
    DrawRectangleLinesEx(r, 2, active ? GOLD : GRAY);

    DrawText(text.c_str(), (int)r.x + 10, (int)(r.y + (r.height - 22) / 2), 22, RAYWHITE);
}
