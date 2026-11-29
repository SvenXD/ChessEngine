#include "../Eval/evaluate.h"
#include "../MakeMove/makemove.h"
#include "../MoveGen/movegen.h"
#include <vector>
#include "transpositiontable.h"
#include "zobrist.h"

constexpr int INF = 50000;
constexpr int MATE_SCORE = 50000;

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

TranspositionTable tt(16);

int negamax(Position& pos, int depth, Move& candidateMove, int ply, int alpha, int beta){

    int ogAlpha = alpha;

    uint64_t hash = Zobrist::createHash(pos);
    Move ttMove   = 0;
    int  ttScore  = 0;
    int  ttDepth  = 0;

    TTFlag ttFlag = TTFlag::TT_NONE;

    if( tt.probe(hash,ttMove,ttScore,ttDepth,ttFlag)){
    
        if (ttDepth >= depth) {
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
    std::vector<Move> moves;
    generate_moves(pos, moves);
    Move dummyMove = 0;
    Move currentBestMove = 0;
    int legalMoves = 0;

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

    TTFlag flag;
    if (best <= ogAlpha) {
        flag = TT_UPPER;
    } else if (best >= beta) {
        flag = TT_LOWER;
    } else {
        flag = TT_EXACT;
    }

    tt.store(hash, currentBestMove, scoreToTt(best, ply), depth, flag);
    return best;
    
}