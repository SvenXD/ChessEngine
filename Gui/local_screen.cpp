#include "Attacks/precomputed.h"
#include "Board/move.h"
#include "Utils/bit_utils.h"
#include "UCI/uci.h"
#include "MoveGen/movegen.h"
#include "MakeMove/makemove.h"
#include "Search/final_rebuilt.h"
#include "Board/zobrist.h"

#include "Gui/ui.h"
#include "Game/game_manager.h"
#include "Players/humanplayer.h"

#include <string>
#include <iostream>

namespace {

struct PieceTextures {
    Texture2D wP, wN, wB, wR, wQ, wK;
    Texture2D bP, bN, bB, bR, bQ, bK;
};

enum class GameState {
    InProgress,
    Checkmate,
    Stalemate
};

constexpr int boardSize = 800;
constexpr int sqSize = 100;
constexpr int panelWidth = 300;
constexpr int screenWidth = boardSize + panelWidth;
constexpr int screenHeight = boardSize;
const char startPosition[] =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

GameManager gameManager;
HumanPlayer humanPlayer;
Position& pos = gameManager.position();
int selectedSq = -1;
bool isDragging = false;
std::string lastUci = "None";
bool botShouldMove = false;
bool gameStatePrinted = false;
GameState gameState = GameState::InProgress;
Texture2D boardTex;
PieceTextures pieceTex;

Texture2D getPieceTexture(const Position& p, Square sq, const PieceTextures& tex) {
    switch (piece_on(p, sq)) {
        case 0: return tex.wP;
        case 1: return tex.wN;
        case 2: return tex.wB;
        case 3: return tex.wR;
        case 4: return tex.wQ;
        case 5: return tex.wK;
        case 6: return tex.bP;
        case 7: return tex.bN;
        case 8: return tex.bB;
        case 9: return tex.bR;
        case 10: return tex.bQ;
        case 11: return tex.bK;
        default: return Texture2D{ 0 };
    }
}

int screenToSquare(float mx, float my) {
    if (mx < 0 || my < 0 || mx >= boardSize || my >= boardSize) {
        return -1;
    }
    int f = mx / sqSize;
    int r = 7 - (static_cast<int>(my) / sqSize);
    return make_square(f, r);
}

void rebuildPosition() {
    gameManager.reset(startPosition);
}

bool isSidePiece(Piece piece, Side side) {
    if (piece == PIECE_NONE) return false;
    return (side == WHITE)
        ? (piece >= W_PAWN && piece <= W_KING)
        : (piece >= B_PAWN && piece <= B_KING);
}

GameState getGameState(const Position& p) {
    FixedList<Move, 256> moves;
    generateMoves(p, moves);

    for (Move move : moves) {
        Position copy = p;
        make_move(copy, move);

        Side movedSide = static_cast<Side>(1 - copy.side_to_move);
        if (!in_check(copy, movedSide)) {
            return GameState::InProgress;
        }
    }

    if (in_check(p, p.side_to_move)) {
        return GameState::Checkmate;
    }

    return GameState::Stalemate;
}

void drawPieceCentered(Texture2D tex, float centerX, float centerY) {
    if (tex.id == 0) return;
    float maxDim = (tex.width > tex.height) ? (float)tex.width : (float)tex.height;
    float scale = (float)sqSize / maxDim;
    float drawW = tex.width * scale;
    float drawH = tex.height * scale;

    Rectangle src = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
    Rectangle dst = { centerX - drawW / 2.0f, centerY - drawH / 2.0f, drawW, drawH };
    DrawTexturePro(tex, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, RL_WHITE);
}

void tryCommitMove(Square fromSq, Square toSq) {
    Square from = fromSq;
    Square to = toSq;

    std::string uci;
    uci += static_cast<char>('a' + file_of(from));
    uci += static_cast<char>('1' + rank_of(from));
    uci += static_cast<char>('a' + file_of(to));
    uci += static_cast<char>('1' + rank_of(to));

    Move move = parse_move(uci, pos);

    std::cout << "Pre check move : --------- " << uci << std::endl;
    if (move == 0) {
        Piece pawn = piece_on(pos, from);
        if (pawn == W_PAWN || pawn == B_PAWN) {
            uci += 'q';
            move = parse_move(uci, pos);
        }
    }

    if (move == 0) {
        return;
    }

    humanPlayer.submitMove(move);
    if (!gameManager.playSelectedMove(humanPlayer)) {
        return;
    }
    uci = move_to_string(move);
    lastUci = uci;
    botShouldMove = true;
    std::cout << "Move: " << uci << "\n";

}

}

void localInit() {
    rebuildPosition();

    selectedSq = -1;
    isDragging = false;
    lastUci = "None";
    botShouldMove = false;
    gameState = getGameState(pos);

    boardTex = LoadTexture("assets/cburnett/blue.png");

    pieceTex.wP = LoadTexture("assets/cburnett/w_pawn_png_shadow_128px.png");
    pieceTex.wN = LoadTexture("assets/cburnett/w_knight_png_shadow_128px.png");
    pieceTex.wB = LoadTexture("assets/cburnett/w_bishop_png_shadow_128px.png");
    pieceTex.wR = LoadTexture("assets/cburnett/w_rook_png_shadow_128px.png");
    pieceTex.wQ = LoadTexture("assets/cburnett/w_queen_png_shadow_128px.png");
    pieceTex.wK = LoadTexture("assets/cburnett/w_king_png_shadow_128px.png");

    pieceTex.bP = LoadTexture("assets/cburnett/b_pawn_png_shadow_128px.png");
    pieceTex.bN = LoadTexture("assets/cburnett/b_knight_png_shadow_128px.png");
    pieceTex.bB = LoadTexture("assets/cburnett/b_bishop_png_shadow_128px.png");
    pieceTex.bR = LoadTexture("assets/cburnett/b_rook_png_shadow_128px.png");
    pieceTex.bQ = LoadTexture("assets/cburnett/b_queen_png_shadow_128px.png");
    pieceTex.bK = LoadTexture("assets/cburnett/b_king_png_shadow_128px.png");
}

void localClose() {
    UnloadTexture(boardTex);
    UnloadTexture(pieceTex.wP); UnloadTexture(pieceTex.wN); UnloadTexture(pieceTex.wB);
    UnloadTexture(pieceTex.wR); UnloadTexture(pieceTex.wQ); UnloadTexture(pieceTex.wK);
    UnloadTexture(pieceTex.bP); UnloadTexture(pieceTex.bN); UnloadTexture(pieceTex.bB);
    UnloadTexture(pieceTex.bR); UnloadTexture(pieceTex.bQ); UnloadTexture(pieceTex.bK);
}

bool localFrame() {
    if (IsKeyPressed(KEY_ESCAPE)){
        return false;
    } 

    GameState currentState = getGameState(pos);
    if (currentState != gameState) {
        gameState = currentState;
    }

    if (gameState == GameState::InProgress  && botShouldMove) {
        Move best = parallelSearch(pos, 6, 4);
        if (best != 0) {
            std::string botUci = move_to_string(best);
            gameManager.playMove(best);
            lastUci = botUci;
            std::cout << "Bot: " << botUci << "\n";
        }
        botShouldMove = false;
    } else if (gameState == GameState::InProgress) {
        Vector2 mouse = GetMousePosition();

        // Mouse button pressed: pick up piece (start drag) or execute click-to-move destination
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int clickedSq = screenToSquare(mouse.x, mouse.y);

            std::cout << "Mouse x pos: " << mouse.x << " | mouse y pos: " << mouse.y << std::endl;

            if (clickedSq != -1) {
                Piece clickedPiece = piece_on(pos, clickedSq);

                if (isSidePiece(clickedPiece, pos.side_to_move)) {
                    selectedSq = clickedSq;
                    isDragging = true;
                } else if (selectedSq != -1) {
                    tryCommitMove(selectedSq, clickedSq);
                    selectedSq = -1;
                    isDragging = false;
                }
            } else {
                selectedSq = -1;
                isDragging = false;
            }
        }

        // Mouse button released: drop dragged piece
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && isDragging) {
            int dropSq = screenToSquare(mouse.x, mouse.y);

            if (dropSq != -1 && dropSq != selectedSq) {
                Piece dropPiece = piece_on(pos, dropSq);
                if (!isSidePiece(dropPiece, pos.side_to_move)) {
                    tryCommitMove(selectedSq, dropSq);
                }
                selectedSq = -1;
            }
            // Released on the same square: keep selectedSq so click-to-move also works
            isDragging = false;
        }
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        selectedSq = -1;
        isDragging = false;
    }

    // ---- Drawing ----
    Rectangle sourceRec = { 0.0f, 0.0f, (float)boardTex.width, (float)boardTex.height };
    Rectangle destRec = { 0.0f, 0.0f, (float)boardSize, (float)boardSize };
    DrawTexturePro(boardTex, sourceRec, destRec, Vector2{ 0.0f, 0.0f }, 0.0f, RL_WHITE);

    if (selectedSq != -1) {
        int sf = selectedSq % 8;
        int sr = selectedSq / 8;
        DrawRectangle(sf * sqSize, (7 - sr) * sqSize, sqSize, sqSize, Color{ 255, 255, 0, 110 });
    }

    for (int r = 7; r >= 0; --r) {
        for (int f = 0; f < 8; ++f) {
            Square sq = make_square(f, r);
            if (isDragging && sq == selectedSq) continue; // Drawn at cursor instead

            Texture2D currentPiece = getPieceTexture(pos, sq, pieceTex);
            if (currentPiece.id == 0) continue;

            float centerX = f * sqSize + sqSize / 2.0f;
            float centerY = (7 - r) * sqSize + sqSize / 2.0f;
            drawPieceCentered(currentPiece, centerX, centerY);
        }
    }

    if (isDragging && selectedSq != -1) {
        Vector2 mouse = GetMousePosition();
        Texture2D draggedTex = getPieceTexture(pos, selectedSq, pieceTex);
        drawPieceCentered(draggedTex, mouse.x, mouse.y);
    }

    DrawRectangle(boardSize, 0, panelWidth, screenHeight, Color{ 45, 45, 45, 255 });
    DrawText("Engine", boardSize + 20, 30, 30, RAYWHITE);

    std::string statusText;
    if (gameState == GameState::Checkmate) {
        Side winner = static_cast<Side>(1 - pos.side_to_move);
        statusText = std::string("Checkmate - ") + (winner == WHITE ? "White wins" : "Black wins");
    } else if (gameState == GameState::Stalemate) {
        statusText = "Stalemate";
    } else {
        statusText = botShouldMove ? "Bot thinking..." : (pos.side_to_move == WHITE ? "White to move" : "Black to move");
    }
    DrawText(statusText.c_str(), boardSize + 20, 80, 20, LIGHTGRAY);
    DrawLine(boardSize + 20, 120, screenWidth - 20, 120, GRAY);
    DrawText("ESC: back to menu", boardSize + 20, screenHeight - 40, 18, GRAY);

    return true;
}
