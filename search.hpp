#include "movegen/move.hpp"
#include "movegen/position.hpp"
#include "movegen/movegen.hpp"
#include "evaluation.hpp"
#include <cstdint>


constexpr int INF = 32000;


template<bool WhiteToMove>
int16_t Search(Position& pos, int depth, bool returnMove = false) {
    // check 50 move rule
    if (pos.HalfmoveClock == 100)
        return 0;

    // check 2-fold repetition
    for (int i = pos.ply - 2; i >= pos.LastIrreversiblePLY; i -= 2)
        if (pos._undoStack[i].Hash == pos.Hash)
            return 0;

    if (depth == 0) return eval(pos);

    move moves[256];
    move* end = Generate<WhiteToMove>(pos, moves);

    if (end == moves) { // no valid moves
        if (pos.Pieces[WhiteToMove ? WhiteKing : BlackKing] & pos.kingDanger) { // checkmate
            return -INF;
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

    if (returnMove) return bestMove;
    return bestScore;
}