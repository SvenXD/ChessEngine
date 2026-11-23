#include "search.h"
#include "../Eval/evaluate.h"
#include "../MoveGen/movegen.h"
#include "../MakeMove/makemove.h"
#include <iostream>


/*

    Negamax is an altermantive to the original MiniMax implementation, the idea of the algorithm is to maximise
    your position or get the highest score, whilst having the lowest one for the opponent, negamax does this also
    but implements it in a single recursion conditional and focusesmore in your side and not in the other

    The returned value is the highest weight acheived, searches in DFS

*/
int negamax(Position& pos, int depth, int ply, Move& candidateMove){
    if(depth == 0){
        return evaluate(pos);
    }

    std::vector<Move> moves;
    generate_moves(pos,moves);

    int legalMoves = 0;
    int best = -INF; 
    Move dummy_move = 0;

    for(const Move& m : moves){
        make_move(pos,m);

        Side sideThatMoved = static_cast<Side>(1-pos.side_to_move);

        if(in_check(pos,sideThatMoved)){
            unmake_move(pos,m);
            continue;
        }

        legalMoves++;
        int score = - negamax(pos,depth-1, ply+1, dummy_move); //Passing down a dummy move to not override root one
        unmake_move(pos,m);

        if(score > best){
            best = score;
            if(ply == 0){   // * ply being 0 means we are at root position
                candidateMove = m;
            }
        }

        if (legalMoves == 0) {
            if (in_check(pos, pos.side_to_move)) {
                return -MATE_SCORE + ply;
            }
            return 0;
        }
    }
    return best;
}

Move searchBestMove(Position& pos, int depth){
    Move candidateMove = 0;
    negamax(pos, depth, 0,candidateMove);
    return candidateMove;
}