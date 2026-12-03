#include "../Eval/evaluate.h"
#include "../MakeMove/makemove.h"
#include "../MoveGen/movegen.h"
#include <vector>
#include <thread>
#include <mutex>
#include "transpositiontable.h"
#include "../Board/zobrist.h"
#include "../Serialization/binary_serializer.h"

constexpr int INF = 50000;
constexpr int MATE_SCORE = 50000;
std::atomic<bool> stopSearch{false};

struct SearchResult {
    Move bestMove = 0;
    int bestScore = -INF;
    int completedDepth = 0;
};
SearchResult globalResult;
std::mutex stopMutex;

inline int scoreToTt(int score, int ply) {
    if (score >  MATE_SCORE - 128) return score + ply;
    if (score < -MATE_SCORE + 128) return score - ply;
    return score;
}

inline int scoreFromTt(int score, int ply) {
    if (score >  MATE_SCORE - 128) return score - ply;
    if (score < -MATE_SCORE + 128) return score + ply;
    return score;
}

static TranspositionTable tt(16);

void saveTranspositionTable(const std::string& file) {
    BinarySerializer::saveTable(file, tt);
}

void loadTranspositionTable(const std::string& file) {
    BinarySerializer::loadTable(file, tt);
}

void clearTranspositionTable(){
    tt.clear();
}

int negamax(Position& pos, int depth, Move& candidateMove, int ply, int alpha, int beta){

    if (stopSearch.load(std::memory_order_relaxed)) {
        return 0;
    }

    int ogAlpha = alpha;

    uint64_t hash = Zobrist::createHash(pos);
    Move ttMove   = 0;
    int  ttScore  = 0;
    int  ttDepth  = 0;

    TTFlag ttFlag = TTFlag::TT_NONE;

    if( tt.probe(hash,ttMove,ttScore,ttDepth,ttFlag)){
    
        if (ply > 0 && ttDepth >= depth) {
            if (ttFlag == TT_EXACT) {
                return scoreFromTt(ttScore, ply);
            }
            if (ttFlag == TT_LOWER && ttScore >= beta) {
                return scoreFromTt(ttScore, ply);;
            }
            if (ttFlag == TT_UPPER && ttScore <= alpha) {
                return scoreFromTt(ttScore, ply);;
            }
        }
    }

    if(depth == 0){
        return evaluate(pos);
    }




    int best = -INF;
    FixedList<Move, 256> moves;
    generateMoves(pos, moves);
    Move dummyMove = 0;
    Move currentBestMove = 0;
    int legalMoves = 0;

    // To ensure if a best move exists, we put it first to look at.
    if(ttMove != 0){
        for(size_t i = 0; i <  moves.size(); i++){
            if(moves[i] == ttMove){
                std::swap(moves[0], moves[i]);
                break;
            }
        }
    }
    
    for(Move m : moves){

        make_move(pos,m);

        // * Checks for moving whilst in check
        Side sideThatMoved = static_cast<Side>(1 - pos.side_to_move);
        if (in_check(pos, sideThatMoved)) {
            unmake_move(pos,m);
            continue;
        }

        legalMoves++;
        int score  = -negamax(pos,depth-1,dummyMove, ply+1, -beta, -alpha);

        unmake_move(pos,m);

        if (stopSearch.load(std::memory_order_relaxed)) {
            return best;
        }

        if(score > best){
            best = score;
            currentBestMove = m;
            if(ply == 0){
                candidateMove = m;
            }
        }


        if(best > alpha){
            alpha = best;
        }

        if(alpha >= beta){
            break;
        }
    }

    if (legalMoves == 0) {
        if (in_check(pos, pos.side_to_move)) {
            return -MATE_SCORE + ply; // Checkmate
        }
        return 0; // Stalemate
    }

    if (!stopSearch.load(std::memory_order_relaxed)) {
        TTFlag flag;
        if (best <= ogAlpha) {
            flag = TT_UPPER;
        } else if (best >= beta) {
            flag = TT_LOWER;
        } else {
            flag = TT_EXACT;
        }

        tt.store(hash, currentBestMove, scoreToTt(best, ply), depth, flag);
    }

    return best;
}

void searchWorker(Position pos, int depth, int threadId){
    Move localMove = 0;

    int startDepth = 1 + (threadId % 3); // Threads start at 1, 2, or 3
    int depthStep  = (threadId % 2 == 0) ? 1 : 2;

    for(int i = startDepth; i <= depth; i += depthStep){
        if(stopSearch.load(std::memory_order_relaxed)){
            break;
        }

        int score = negamax(pos, i, localMove, 0, -INF, INF);

        if (!stopSearch.load(std::memory_order_relaxed) && localMove != 0) {
            std::lock_guard<std::mutex> lock(stopMutex);
            if (i > globalResult.completedDepth) {
                globalResult.completedDepth = i;
                globalResult.bestMove = localMove;
                globalResult.bestScore = score;
            }
            if (threadId == 0 && i == depth) {
                stopSearch.store(true, std::memory_order_relaxed);
                break;
            }
        }
    }

    if (threadId == 0) {
        stopSearch.store(true, std::memory_order_relaxed);
    }
}

Move parallelSearch(Position& pos, int maxDepth, int numThreads){
    globalResult = SearchResult{};
    stopSearch.store(false, std::memory_order_relaxed);
    std::vector<std::thread> threads;

    for(int i = 1; i < numThreads; i++){
        threads.emplace_back(searchWorker,pos,maxDepth,i);
    }

    searchWorker(pos, maxDepth, 0);

    for (auto& t : threads) {
        t.join();
    }

    Move bestMove = globalResult.bestMove;
    if (bestMove != 0) {
        FixedList<Move, 256> moves;
        generateMoves(pos, moves);
        bool legal = false;

        for (Move move : moves) {
            if (move == bestMove) {
                Position copy = pos;
                make_move(copy, move);
                if (!in_check(copy, pos.side_to_move)) {
                    legal = true;
                }
                break;
            }
        }

        if (!legal) {
            return 0;
        }
    }

    return bestMove;

}