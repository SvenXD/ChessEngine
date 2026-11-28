#include "new_search.h"
#include "../Eval/evaluate.h"
#include "../MoveGen/movegen.h"
#include "../MakeMove/makemove.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <thread>
#include <vector>

constexpr int MAX_PLY = 128;
constexpr int PIECE_VALUE[6] = { 100, 300, 300, 500, 900, 0 };

// ---------------------------------------------------------
// ADDED: Lockless Transposition Table (XOR trick for Lazy SMP)
// ---------------------------------------------------------
enum TTFlag : uint8_t { TT_NONE = 0, TT_EXACT = 1, TT_LOWER = 2, TT_UPPER = 3 };

struct TTEntry {
    std::atomic<uint64_t> key{0};
    std::atomic<uint64_t> data{0};
};

constexpr size_t TT_SIZE = 1 << 20; // ~16 MB
constexpr size_t TT_MASK = TT_SIZE - 1;
TTEntry tt[TT_SIZE];

static uint64_t position_hash(const Position& pos) {
    uint64_t hash = 14695981039346656037ULL;
    const auto mix = [&hash](uint64_t value) {
        for (int i = 0; i < 8; ++i) {
            hash ^= static_cast<uint8_t>(value);
            hash *= 1099511628211ULL;
            value >>= 8;
        }
    };

    for (Bitboard pieces : pos.pieces) {
        mix(pieces);
    }
    mix(static_cast<uint64_t>(pos.side_to_move));
    mix(pos.castling_rights);
    mix(static_cast<uint64_t>(pos.ep_square + 1));
    return hash;
}

inline int score_to_tt(int score, int ply) {
    if (score >  MATE_SCORE - MAX_PLY) return score + ply;
    if (score < -MATE_SCORE + MAX_PLY) return score - ply;
    return score;
}

inline int score_from_tt(int score, int ply) {
    if (score >  MATE_SCORE - MAX_PLY) return score - ply;
    if (score < -MATE_SCORE + MAX_PLY) return score + ply;
    return score;
}

inline void store_tt(uint64_t key, int depth, int score, TTFlag flag, Move best_move, int ply) {
    TTEntry& entry = tt[key & TT_MASK];
    uint64_t raw = entry.data.load(std::memory_order_relaxed);
    int old_depth = static_cast<int8_t>((raw >> 48) & 0xFF);

    if (entry.key.load(std::memory_order_relaxed) == 0 || depth >= old_depth) {
        uint64_t d = static_cast<uint16_t>(score_to_tt(score, ply))
                   | (static_cast<uint64_t>(static_cast<uint32_t>(best_move)) << 16)
                   | (static_cast<uint64_t>(static_cast<uint8_t>(depth))      << 48)
                   | (static_cast<uint64_t>(static_cast<uint8_t>(flag))       << 56);
        entry.key.store(key ^ d, std::memory_order_relaxed);
        entry.data.store(d,      std::memory_order_relaxed);
    }
}

inline bool probe_tt(uint64_t key, int depth, int alpha, int beta, int ply,
                     int& out_score, Move& out_move) {
    const TTEntry& entry = tt[key & TT_MASK];
    uint64_t k = entry.key.load(std::memory_order_relaxed);
    uint64_t d = entry.data.load(std::memory_order_relaxed);
    if ((k ^ d) != key) return false;

    int tt_score  = static_cast<int16_t>(d & 0xFFFF);
    out_move      = static_cast<Move>((d >> 16) & 0xFFFFFFFF);
    int tt_depth  = static_cast<int8_t>((d >> 48) & 0xFF);
    TTFlag flag   = static_cast<TTFlag>((d >> 56) & 0xFF);
    if (flag == TT_NONE) return false;

    if (tt_depth >= depth) {
        int score = score_from_tt(tt_score, ply);
        if (flag == TT_EXACT)                   { out_score = score; return true; }
        if (flag == TT_LOWER && score >= beta)  { out_score = score; return true; }
        if (flag == TT_UPPER && score <= alpha) { out_score = score; return true; }
    }
    return false;
}

// ---------------------------------------------------------
// ADDED: Per-Thread Search State (Replaces global killers[])
// ---------------------------------------------------------
std::atomic<bool> g_stop_search{false};

struct ThreadData {
    int thread_id;
    Move killers[MAX_PLY][2];
    uint64_t nodes = 0;
    std::chrono::steady_clock::time_point deadline;

    ThreadData(int id, std::chrono::steady_clock::time_point dl)
        : thread_id(id), deadline(dl) {
        std::memset(killers, 0, sizeof(killers));
    }

    inline bool should_stop() {
        ++nodes;
        if ((nodes & 255) == 0) {
            if (thread_id == 0 && std::chrono::steady_clock::now() >= deadline) {
                g_stop_search.store(true, std::memory_order_relaxed);
            }
            return g_stop_search.load(std::memory_order_relaxed);
        }
        return false;
    }
};

// Assign a heuristic priority score to a move
inline int score_move(const Position& pos, Move m, int ply, Move tt_move, const ThreadData& td) {
    if (m == tt_move && tt_move != 0) return 30000; // ADDED: TT move goes first

    if (is_capture(m)) {
        Piece victim_piece   = piece_on(pos, to_sq(m));
        Piece attacker_piece = piece_on(pos, from_sq(m));

        // En passant lands on an empty square (PIECE_NONE), so victim is a PAWN
        int victim   = (victim_piece == PIECE_NONE) ? PAWN : (victim_piece % 6);
        int attacker = attacker_piece % 6;

        return 10000 + PIECE_VALUE[victim] * 10 - PIECE_VALUE[attacker];
    }

    if (ply < MAX_PLY) { // FIXED: bounds guard
        if (m == td.killers[ply][0]) return 9000;
        if (m == td.killers[ply][1]) return 8000;
    }
    if (is_promotion(m)) return 7000;

    return 0;
}

// Sort moves in descending order using Insertion Sort (fast on small lists of ~35 moves)
void order_moves(const Position& pos, std::vector<Move>& moves, int ply,
                 Move tt_move, const ThreadData& td) {
    int scores[256];
    const size_t count = moves.size();

    for (size_t i = 0; i < count; ++i) {
        scores[i] = score_move(pos, moves[i], ply, tt_move, td);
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

// ---------------------------------------------------------
// ADDED: Quiescence Search (Prevents horizon effect at depth 0)
// ---------------------------------------------------------
int quiescence(Position& pos, int alpha, int beta, ThreadData& td) {
    if (td.should_stop()) return 0;

    int stand_pat = evaluate(pos);
    if (stand_pat >= beta) return beta;
    if (stand_pat > alpha) alpha = stand_pat;

    std::vector<Move> moves;
    generate_moves(pos, moves);
    order_moves(pos, moves, 0, 0, td);

    for (const Move& m : moves) {
        if (!is_capture(m) && !is_promotion(m)) continue;

        make_move(pos, m);
        Side sideThatMoved = static_cast<Side>(1 - pos.side_to_move);
        if (in_check(pos, sideThatMoved)) {
            unmake_move(pos, m);
            continue;
        }

        int score = -quiescence(pos, -beta, -alpha, td);
        unmake_move(pos, m);

        if (g_stop_search.load(std::memory_order_relaxed)) return 0;
        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }

    return alpha;
}

/*
    Negamax is an altermantive to the original MiniMax implementation, the idea of the algorithm is to maximise
    your position or get the highest score, whilst having the lowest one for the opponent, negamax does this also
    but implements it in a single recursion conditional and focusesmore in your side and not in the other

    The returned value is the highest weight acheived, searches in DFS

    * Alpha represents the lower bound or the minimun we should expect as a threshold, ej a +3 move, if we find moves
    * that are lower than that, they are WORTHLESS AND USELESS since we have a better one, its our BEST move
    * 
    * Beta represents the upper bound, or in the rivals case, their own lower bound, and if theyr lower bound beats ours
    * then it means that its an useless branch where they are winning
    ! They will try to find the best move that benefits them and thats the comparizon, fi they have a +6 move, they WONT play
    ! the -1249149231295 points lose for them, and if they have even after a 6.1 move, it wont matter still since they have a move that
    ! makes their position way better than ours originally
*/
int negamax(Position& pos, int depth, int alpha, int beta, int ply, ThreadData& td, Move prev_best, Move& candidateMove) {
    if (td.should_stop()) return 0;

    int orig_alpha = alpha;
    uint64_t hash = position_hash(pos);
    Move tt_move   = 0;
    int  tt_score  = 0;

    // ADDED: TT Probe
    if (ply > 0 && probe_tt(hash, depth, alpha, beta, ply, tt_score, tt_move)) {
        return tt_score;
    }
    if (ply == 0 && prev_best != 0) {
        tt_move = prev_best;
    }

    // ADDED: Check extension so quiescence is never entered while in check
    if (in_check(pos, pos.side_to_move)) {
        ++depth;
    }

    if (depth <= 0) {
        return quiescence(pos, alpha, beta, td); 
    }

    std::vector<Move> moves;
    generate_moves(pos, moves);
    order_moves(pos, moves, ply, tt_move, td);

    int legalMoves  = 0;
    int best        = -INF;
    Move local_best = 0; // ADDED: tracks best move at this node for TT storage
    Move dummy_move = 0;

    for (const Move& m : moves) {
        make_move(pos, m);

        Side sideThatMoved = static_cast<Side>(1 - pos.side_to_move);

        if (in_check(pos, sideThatMoved)) {
            unmake_move(pos, m);
            continue;
        }

        legalMoves++;
        int score = -negamax(pos, depth - 1, -beta, -alpha, ply + 1, td, 0, dummy_move); // Passing down a dummy move to not override root one
        unmake_move(pos, m);

        if (g_stop_search.load(std::memory_order_relaxed)) return 0;

        if (score > best) {
            best       = score;
            local_best = m;
            if (ply == 0) {   // * ply being 0 means we are at root position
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
                if (td.killers[ply][0] != m) {
                    td.killers[ply][1] = td.killers[ply][0];
                    td.killers[ply][0] = m;
                }
            }
            break;
        }
    }

    // FIXED: Moved outside the for-loop so checkmate/stalemate actually triggers
    if (legalMoves == 0) {
        if (in_check(pos, pos.side_to_move)) {
            return -MATE_SCORE + ply;
        }
        return 0;
    }

    // ADDED: Store node result in TT
    TTFlag flag = TT_EXACT;
    if (best <= orig_alpha)  flag = TT_UPPER;
    else if (best >= beta)   flag = TT_LOWER;
    store_tt(hash, depth, best, flag, local_best, ply);

    return best;
}

// ---------------------------------------------------------
// ADDED: Iterative Deepening + Lazy SMP Worker
// ---------------------------------------------------------
void worker_search(Position pos, int max_depth,
                   std::chrono::steady_clock::time_point deadline,
                   int thread_id, Move& out_best_move) {
    ThreadData td(thread_id, deadline);
    Move best_move = 0;
    int start_depth = (thread_id > 0 && (thread_id % 2 == 1)) ? 2 : 1;

    for (int depth = start_depth; depth <= max_depth; ++depth) {
        if (g_stop_search.load(std::memory_order_relaxed)) break;

        Move iter_best = 0;
        int score = negamax(pos, depth, -INF, INF, 0, td, best_move, iter_best);

        if (g_stop_search.load(std::memory_order_relaxed)) break;
        if (iter_best != 0) best_move = iter_best;

        if (thread_id == 0) {
            std::cout << "info depth " << depth
                      << " score cp "   << score
                      << " nodes "      << td.nodes << "\n";
            if (depth == max_depth) {
                g_stop_search.store(true, std::memory_order_relaxed);
            }
        }
    }

    if (thread_id == 0) {
        out_best_move = best_move;
    }
}

static Move first_legal_move(Position& pos) {
    std::vector<Move> moves;
    generate_moves(pos, moves);
    for (Move move : moves) {
        make_move(pos, move);
        Side moved_side = static_cast<Side>(1 - pos.side_to_move);
        bool legal = !in_check(pos, moved_side);
        unmake_move(pos, move);
        if (legal) return move;
    }
    return 0;
}

static Move run_search(Position& pos, int max_depth,
                       std::chrono::steady_clock::time_point deadline,
                       int num_threads) {
    if (num_threads < 1) num_threads = 1;
    g_stop_search.store(false, std::memory_order_relaxed);

    Move candidateMove = first_legal_move(pos);
    if (candidateMove == 0) return 0;

    std::vector<std::thread> workers;
    workers.reserve(num_threads - 1);
    for (int id = 1; id < num_threads; ++id) {
        workers.emplace_back(worker_search, pos, max_depth, deadline, id,
                             std::ref(candidateMove));
    }

    worker_search(pos, max_depth, deadline, 0, candidateMove);

    g_stop_search.store(true, std::memory_order_relaxed);
    for (auto& t : workers) {
        if (t.joinable()) t.join();
    }

    return candidateMove;
}

Move searchBestMove(Position& pos, int depth, int num_threads) {
    if (depth < 1) return 0;
    return run_search(pos, depth,
                      std::chrono::steady_clock::time_point::max(),
                      num_threads);
}

Move searchBestMoveTimed(Position& pos, int time_ms, int num_threads) {
    const auto deadline = std::chrono::steady_clock::now() +
        std::chrono::milliseconds(std::max(0, time_ms));
    const int max_depth = std::numeric_limits<int>::max();
    return run_search(pos, max_depth, deadline, num_threads);
}