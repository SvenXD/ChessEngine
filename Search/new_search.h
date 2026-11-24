#pragma once
#include "../Board/position.h"
#include "../Board/move.h"

constexpr int INF        = 50000;
constexpr int MATE_SCORE = 49000;

Move searchBestMoveTimed(Position& pos, int time_ms, int num_threads = 4);
Move searchBestMove(Position& pos, int depth, int num_threads = 4);