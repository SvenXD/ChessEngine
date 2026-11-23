#include "search.h"
#include "../Eval/evaluate.h"
#include "../MoveGen/movegen.h"
#include "../MakeMove/makemove.h"
#include <iostream>


constexpr int MAX_PLY = 128;

constexpr int PIECE_VALUE[6] = { 100, 300, 300, 500, 900, 0 };
Move killers[MAX_PLY][2];

// Assign a heuristic priority score to a move
inline int score_move(const Position& pos, Move m, int ply) {
    if (is_capture(m)) {
        Piece victim_piece   = piece_on(pos, to_sq(m));
        Piece attacker_piece = piece_on(pos, from_sq(m));

    // En passant lands on an empty square (PIECE_NONE), so victim is a PAWN
        int victim   = (victim_piece == PIECE_NONE) ? PAWN : (victim_piece % 6);
        int attacker = attacker_piece % 6;

        return 10000 + PIECE_VALUE[victim] * 10 - PIECE_VALUE[attacker];
    }

    if (m == killers[ply][0]) return 9000;
    if (m == killers[ply][1]) return 8000;
    if (is_promotion(m))      return 7000;

    return 0;
}

// Sort moves in descending order using Insertion Sort (fast on small lists of ~35 moves)
void order_moves(const Position& pos, std::vector<Move>& moves, int ply) {
    int scores[256];
    const size_t count = moves.size();

    for (size_t i = 0; i < count; ++i) {
        scores[i] = score_move(pos, moves[i], ply);
    }

    for (size_t i = 1; i < count; ++i) {
        Move cur_move  = moves[i];
        int  cur_score = scores[i];
        size_t j = i;

        while (j > 0 && scores[j - 1] < cur_score) {
            moves[j]  = moves[j - 1];
            scores[j] = scores[j - 1];
            --j;
        }
        moves[j]  = cur_move;
        scores[j] = cur_score;
    }
}
/*

    Negamax is an altermantive to the original MiniMax implementation, the idea of the algorithm is to maximise
    your position or get the highest score, whilst having the lowest one for the opponent, negamax does this also
    but implements it in a single recursion conditional and focusesmore in your side and not in the other

    The returned value is the highest weight acheived, searches in DFS


    * Alpha-Beta implementation is included within the function, the main idea is, if your oponent makes a better move
    * (beta) will negate alpha (your move) and you will have a negative score, meaning its not worh searching that branch
    * 
    * 
*/
int negamax(Position& pos, int depth, int alpha, int beta, int ply, Move& candidateMove){
    if(depth == 0){
        return evaluate(pos);
    }

    std::vector<Move> moves;
    generate_moves(pos,moves);
    order_moves(pos, moves, ply);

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
        int score = - negamax(pos,depth-1,-beta, - alpha, ply+1, dummy_move); //Passing down a dummy move to not override root one
        unmake_move(pos,m);

        if(score > best){
            best = score;
            if(ply == 0){   // * ply being 0 means we are at root position
                candidateMove = m;
            }
        }

        if (score > alpha) {
            alpha = score;
        }

        // Beta cutoff: opponent already has a better option earlier in the tree,
        // so they will never allow this position to be reached.
        if (alpha >= beta) {
            if (!is_capture(m) && ply < MAX_PLY) {
                if (killers[ply][0] != m) {
                    killers[ply][1] = killers[ply][0];
                    killers[ply][0] = m;
                }
            }
            break;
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
    negamax(pos, depth, 0,-INF, INF, candidateMove);
    return candidateMove;
}