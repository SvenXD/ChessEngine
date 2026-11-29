#include "../Eval/evaluate.h"
#include "../MakeMove/makemove.h"
#include "../MoveGen/movegen.h"
#include <vector>

static int INF = 50000;

int negamax(Position& pos, int depth, Move& candidateMove, int ply, int alpha, int beta){
    if(depth == 0){
        return evaluate(pos);
    }

    int best = -INF;
    std::vector<Move> moves;
    generate_moves(pos, moves);
    Move dummyMove = 0;

    for(Move m : moves){

        make_move(pos,m);

        int score  = -negamax(pos,depth-1,dummyMove, ply+1, -beta, -alpha);

        unmake_move(pos,m);

        if(score > best){
            best = score;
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

    return best;
    
}