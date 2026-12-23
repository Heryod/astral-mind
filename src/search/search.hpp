#include "core/move.hpp"
#include "core/position.hpp"
#include "core/movegen.hpp"
#include "eval/evaluation.hpp"
#include <cstdint>
#include <iostream>


constexpr int INF = 32000;


template<bool WhiteToMove>
int16_t Search(Position& pos, int depth, bool returnMove = false) {
    // check 50 move rule
    if (pos.HalfmoveClock == 100)
        return 0;

    // check 3-fold repetition
    int repetitions = 0;
    for (int i = pos.ply - 2; i >= pos.LastIrreversiblePLY; i -= 2)
        if (pos._undoStack[i].Hash == pos.Hash)
            repetitions += 1;
    if (repetitions >= 2) return 0;

    if (depth == 0) return eval<WhiteToMove>(pos);

    move moves[256];
    move* end = Generate<WhiteToMove>(pos, moves);

    if (end == moves) { // no valid moves
        if (pos.Pieces[WhiteToMove ? WhiteKing : BlackKing] & pos.kingDanger) { // checkmate
            return -INF + pos.ply;
        }
        return 0; // stalemate
    }

    int16_t bestScore = -INF;
    move bestMove = moves[0];

    for (move* m = moves; m < end; ++m) {
        pos.MakeMove<WhiteToMove>(*m);
        int score = -Search<!WhiteToMove>(pos, depth - 1);
        pos.UnmakeMove<WhiteToMove>(*m);

        if (score > bestScore) {
            bestScore = score;
            bestMove = *m;
        }
    }

    if (returnMove) {
        std::cout << "info depth " << depth
                  << " score cp " << bestScore
                  << " pv " << ToUci(bestMove) << "\n";
        return bestMove;
    }
    return bestScore;
}