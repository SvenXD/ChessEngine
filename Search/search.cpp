#include "search.h"
#include "../Eval/evaluate.h"
#include "../MoveGen/movegen.h"
#include "../MakeMove/makemove.h"
#include <chrono>
#include <cstring>
#include <iostream>
#include <vector>

namespace {

struct SearchControl {
    std::chrono::steady_clock::time_point deadline;
    std::uint64_t nodes = 0;
    bool stopped = false;

    bool time_expired() {
        ++nodes;
        if ((nodes == 1 || (nodes & 255) == 0) &&
            std::chrono::steady_clock::now() >= deadline) {
            stopped = true;
        }
        return stopped;
    }
};

// ----- Move ordering helpers -----

constexpr int PIECE_VALUE_[6] = { 100, 300, 300, 500, 900, 0 };
constexpr int MAX_PLY = 128;

Move killers[MAX_PLY][2];

inline int piece_type_on(const Position& pos, Square sq) {
    Bitboard bit = 1ULL << sq;
    for (int pt = PAWN; pt <= KING; ++pt) {
        if (pos.pieces[pt]     & bit) return pt;
        if (pos.pieces[pt + 6] & bit) return pt + 6;
    }
    return -1;
}

inline int score_move(const Position& pos, Move m, int ply) {
    if (is_capture(m)) {
        int v = piece_type_on(pos, to_sq(m));
        int a = piece_type_on(pos, from_sq(m));
        return 10000 + PIECE_VALUE_[v] * 10 - PIECE_VALUE_[a];
    }
    if (m == killers[ply][0]) return 9000;
    if (m == killers[ply][1]) return 8000;
    if (is_promotion(m))      return 7000;
    return 0;
}

inline void order_moves(const Position& pos, std::vector<Move>& moves, int ply) {
    std::vector<int> scores(moves.size());
    for (size_t i = 0; i < moves.size(); ++i)
        scores[i] = score_move(pos, moves[i], ply);

    // insertion sort, descending
    for (size_t i = 1; i < moves.size(); ++i) {
        Move mi = moves[i];
        int  si = scores[i];
        size_t j = i;
        while (j > 0 && scores[j - 1] < si) {
            moves[j]  = moves[j - 1];
            scores[j] = scores[j - 1];
            --j;
        }
        moves[j]  = mi;
        scores[j] = si;
    }
}

// ----- Negamax -----

bool negamax(Position& pos, int depth, int alpha, int beta,
             int ply, SearchControl& control, int& result) {
    if (control.time_expired()) return false;

    if (depth == 0) {
        std::vector<Move> moves;
        generate_moves(pos, moves);
        int legal = 0;
        for (auto& m : moves) {
            make_move(pos, m);
            Side mover = static_cast<Side>(1 - pos.side_to_move);
            bool in = in_check(pos, mover);
            unmake_move(pos, m);
            if (!in) ++legal;
        }
        if (legal == 0) {
            result = in_check(pos, pos.side_to_move) ? -MATE_SCORE : 0;
        } else {
            result = evaluate(pos);
        }
        return true;
    }

    std::vector<Move> moves;
    generate_moves(pos, moves);
    order_moves(pos, moves, ply);              // <-- NEW: order before loop

    int legal_moves_count = 0;
    int best_score = -INF;

    for (const auto& move : moves) {
        make_move(pos, move);

        Side side_that_moved = static_cast<Side>(1 - pos.side_to_move);
        if (in_check(pos, side_that_moved)) {
            unmake_move(pos, move);
            continue;
        }

        ++legal_moves_count;
        int child_score;
        bool completed = negamax(pos, depth - 1, -beta, -alpha,
                                 ply + 1, control, child_score);
        unmake_move(pos, move);
        if (!completed) return false;

        int score = -child_score;
        if (score > best_score) best_score = score;
        if (score > alpha)      alpha = score;
        if (alpha >= beta) {
            // <-- NEW: remember quiet moves that caused a cutoff
            if (!is_capture(move)) {
                killers[ply][1] = killers[ply][0];
                killers[ply][0] = move;
            }
            break;
        }
    }

    if (legal_moves_count == 0) {
        result = in_check(pos, pos.side_to_move) ? -MATE_SCORE + depth : 0;
        return true;
    }

    result = best_score;
    return true;
}

// ----- Root -----

Move search_best_move_impl(Position& pos, int max_depth,
                           std::chrono::steady_clock::time_point deadline) {
    std::vector<Move> moves;
    generate_moves(pos, moves);

    Move best_move = 0;
    for (const auto& move : moves) {
        make_move(pos, move);
        Side side_that_moved = static_cast<Side>(1 - pos.side_to_move);
        bool legal = !in_check(pos, side_that_moved);
        unmake_move(pos, move);
        if (legal) { best_move = move; break; }
    }
    if (best_move == 0) return 0;

    std::memset(killers, 0, sizeof(killers));   // <-- NEW: clear killers per search

    SearchControl control{deadline};
    int best_score = -INF;

    for (int depth = 1; depth <= max_depth; ++depth) {
        Move iteration_best_move  = 0;
        int  iteration_best_score = -INF;
        int  alpha = -INF;
        bool completed_iteration = true;

        // <-- NEW: order root moves with PV = previous iteration's best
        order_moves(pos, moves, 0);
        if (iteration_best_move != 0) { /* no-op, ordering already done */ }

        for (const auto& move : moves) {
            make_move(pos, move);
            Side side_that_moved = static_cast<Side>(1 - pos.side_to_move);
            if (in_check(pos, side_that_moved)) {
                unmake_move(pos, move);
                continue;
            }

            int child_score;
            bool completed = negamax(pos, depth - 1, -INF, -alpha,
                                     1, control, child_score);
            unmake_move(pos, move);
            if (!completed) { completed_iteration = false; break; }

            int score = -child_score;
            if (score > iteration_best_score) {
                iteration_best_score = score;
                iteration_best_move  = move;
            }
            if (score > alpha) alpha = score;
        }

        if (!completed_iteration) break;

        best_move  = iteration_best_move;
        best_score = iteration_best_score;
        std::cout << "info depth " << depth
                  << " score cp "   << best_score
                  << " nodes "      << control.nodes
                  << std::endl;
    }

    return best_move;
}

} // namespace

Move search_best_move(Position& pos, int depth) {
    return search_best_move_impl(pos, depth,
                                 std::chrono::steady_clock::time_point::max());
}

Move search_best_move_timed(Position& pos, std::chrono::milliseconds time_limit) {
    return search_best_move_impl(pos, 2147483647,
                                 std::chrono::steady_clock::now() + time_limit);
}