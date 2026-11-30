#pragma once
#include "../Board/position.h"
#include "../Board/move.h"

constexpr int INF = 50000;
constexpr int MATE_SCORE = 50000;

Move parallelSearch(Position& pos, int maxDepth, int numThreads);