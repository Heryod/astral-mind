#include "core/move.hpp"
#include "core/position.hpp"
#include "core/movegen.hpp"
#include "eval/evaluation.hpp"
#include <cstdint>
#include <iostream>
#include <algorithm>

#include "transpositionTable.hpp"

constexpr int INF = 32000;

constexpr inline int16_t maxi(int16_t a, int16_t b) { return a > b ? a : b; };

constexpr inline bool compMove(const move& a, const move& b)
{
    // a = FFFFTTTTTTSSSSSS
    // b = FFFFTTTTTTSSSSSS
    return IsCapture(a) && !IsCapture(b);
}

inline void moveOrderingSimple(move* begin, move* end) noexcept {
    std::sort(begin, end, compMove);
}


template<bool WhiteToMove>
int16_t SearchBase(Position& pos, int depth, int& nodesChecked, move& mBack, bool returnMove = false) {
    // check 50 move rule
    if (pos.HalfmoveClock == 100)
        return 0;

    // check 3-fold repetition
    int repetitions = 0;
    for (int i = pos.ply - 2; i >= pos.LastIrreversiblePLY; i -= 2)
        if (pos._undoStack[i].Hash == pos.Hash)
            repetitions += 1;
    if (repetitions >= 2){
        return 0;
    }

    if (depth == 0) return eval<WhiteToMove>(pos);

    move moves[256];
    move* end = Generate<WhiteToMove>(pos, moves);

    if (end == moves) { // no valid moves
        if (pos.Pieces[WhiteToMove ? WhiteKing : BlackKing] & pos.kingDanger) { // checkmate
            return -INF + pos.ply;
        }
        return 0; // stalemate
    }

    moveOrderingSimple(moves, end);

    int16_t bestScore = -INF;
    move bestMove = moves[0];

    for (move* m = moves; m < end; ++m) {
        // if (returnMove) std::cout << "checking: " << ToUci(*m) << '\n';
        // nodesChecked++;
        pos.MakeMove<WhiteToMove>(*m);
        int score = -SearchBase<!WhiteToMove>(pos, depth - 1, nodesChecked, mBack);
        pos.UnmakeMove<WhiteToMove>(*m);

        if (score > bestScore) {
            bestScore = score;
            bestMove = *m;
        }
    }

    if (returnMove) {
        // std::cout << "info func SearchBase "
           std::cout << "info depth " << depth
                  << " score cp " << bestScore
                  << " pv " << ToUci(bestMove) << "\n";
        // return bestMove;
        mBack = bestMove;
        return bestScore;
    }
    return bestScore;
}

template<bool WhiteToMove>
int16_t Search(Position& pos, int depth, int16_t alpha, int16_t beta, int& nodesChecked, move& mBack, bool returnMove = false) { //alpha beta pruning
    
    // check 50 move rule
    if (pos.HalfmoveClock == 100)
    return 0;

    // check 3-fold repetition
    int repetitions = 0;
    for (int i = pos.ply - 2; i >= pos.LastIrreversiblePLY; i -= 2)
        if (pos._undoStack[i].Hash == pos.Hash)
            repetitions += 1;
    if (repetitions >= 2){
        return 0;
    }

    if (depth == 0) return eval<WhiteToMove>(pos);

    move moves[256];
    move* end = Generate<WhiteToMove>(pos, moves);

    if (end == moves) { // no valid moves
        if (pos.Pieces[WhiteToMove ? WhiteKing : BlackKing] & pos.kingDanger) { // checkmate
            return -INF + pos.ply;
        }
        return 0; // stalemate
    }

    // moveOrderingSimple(moves, end);

    int16_t bestScore = -INF;
    move bestMove = moves[0];


    for (move* m = moves; m < end; ++m) {
        // nodesChecked++;
        pos.MakeMove<WhiteToMove>(*m);
        int score = -Search<!WhiteToMove>(pos, depth - 1, -beta, -alpha, nodesChecked, mBack);
        pos.UnmakeMove<WhiteToMove>(*m);


        if (score > bestScore) {
            bestScore = score;
            bestMove = *m;
        }
        if (score > alpha) {
            alpha = score;
        }
        if (returnMove) {
            mBack = bestMove;
        }
        if (alpha >= beta) {
            //return beta; //fail-hard
            return bestScore; //fail-soft
        }
    }

    if (returnMove) {
        // std::cout << "info func Search "
         std::cout << "info depth " << depth
                  << " score cp " << bestScore
                  << " pv " << ToUci(bestMove) << "\n";
        // return bestMove;
        mBack = bestMove;
        return bestScore;
    }
    //return alpha for fail-hard
    return bestScore;
}

// template<bool WhiteToMove>
// int16_t SearchPVS(Position& pos, int depth, int16_t alpha, int16_t beta, int& nodesChecked, move& mBack, bool returnMove = false) { //principal variation depth

//     bool fFoundPv = false;

//     // check 50 move rule
//     if (pos.HalfmoveClock == 100)
//         return 0;

//     // check 3-fold repetition
//     int repetitions = 0;
//     for (int i = pos.ply - 2; i >= pos.LastIrreversiblePLY; i -= 2)
//         if (pos._undoStack[i].Hash == pos.Hash)
//             repetitions += 1;
//     if (repetitions >= 2){
//         return 0;
//     }
    
//     if (depth == 0) return eval<WhiteToMove>(pos);

//     move moves[256];
//     move* end = Generate<WhiteToMove>(pos, moves);

//     if (end == moves) { // no valid moves
//         if (pos.Pieces[WhiteToMove ? WhiteKing : BlackKing] & pos.kingDanger) { // checkmate
//             return -INF + pos.ply;
//         }
//         return 0; // stalemate
//     }

//     // moveOrderingSimple(moves, end);

//     int16_t bestScore = -INF;
//     move bestMove = moves[0];

//     for (move* m = moves; m < end; ++m) {
//         // nodesChecked++;
//         pos.MakeMove<WhiteToMove>(*m);
//         int score;
//         if (fFoundPv) {
//             score = -SearchPVS<!WhiteToMove>(pos, depth - 1, -alpha - 1, -alpha, nodesChecked, mBack);

//             if ((score> alpha) && (score < beta)) // Check for failure.

//                 score = -SearchPVS<!WhiteToMove>(pos, depth - 1, -beta, -alpha, nodesChecked, mBack);
//         }
//         else {
//             score = -SearchPVS<!WhiteToMove>(pos, depth - 1, -beta, -alpha, nodesChecked, mBack);
//         }
//         pos.UnmakeMove<WhiteToMove>(*m);

//          if (score > bestScore) {
//             bestScore = score;
//             bestMove = *m;
//         }
//         if (score > alpha) {
//             alpha = score;
//         }
//         if (returnMove) {
//             mBack = bestMove;
//         }
//         if (alpha >= beta) {
//             //return beta; //fail-hard
//             return bestScore; //fail-soft
//         }
//     }

//     if (returnMove) {
//         // std::cout << "info fun SearchPVS " 
//             std::cout << "info depth " << depth
//                   << " score cp " << bestScore
//                   << " pv " << ToUci(bestMove) << "\n";
//         // return bestMove;
//         mBack = bestMove;
//         return bestScore;
//     }
//     //return alpha for fail-hard
//     return bestScore;
// }

template<bool WhiteToMove>
int16_t SearchTT(Position& pos, int depth, int16_t alpha, int16_t beta, int& nodesChecked, move& mBack, bool returnMove = false) { //principal variation depth

    // std::cout << depth << '\n';

    bool fFoundPv = false;
    uint16_t hashf = hashfALPHA;

    int16_t val;
    if (!returnMove){
        if ((val = transpositions.probe(pos.Hash, depth, alpha, beta)) != VAL_UNKNOWN)
            return val;
    }

    // check 50 move rule
    if (pos.HalfmoveClock == 100){
        if (depth >= 0) {
            transpositions.record(pos, depth, hashfEXACT, 0, 0);
        }
        return 0;
    }

    // check 3-fold repetition
    int repetitions = 0;
    for (int i = pos.ply - 2; i >= pos.LastIrreversiblePLY; i -= 2)
        if (pos._undoStack[i].Hash == pos.Hash)
            repetitions += 1;
    if (repetitions >= 2){
        transpositions.record(pos, depth, hashfEXACT, 0, 0);
        return 0;
    }

    if (depth == 0) {
        int16_t score = eval<WhiteToMove>(pos);
        transpositions.record(pos, depth, hashfEXACT, score, 0);
        return score;
    }

    move moves[256];
    move* end = Generate<WhiteToMove>(pos, moves);

    if (end == moves) { // no valid moves
        if (pos.Pieces[WhiteToMove ? WhiteKing : BlackKing] & pos.kingDanger) { // checkmate
            transpositions.record(pos, depth, hashfEXACT, -INF + pos.ply, 0);
            return -INF + pos.ply;
        }
        transpositions.record(pos, depth, hashfEXACT, 0, 0);
        return 0; // stalemate
    }

    moveOrderingSimple(moves, end);

    int16_t bestScore = -INF;
    move bestMove = moves[0];

    for (move* m = moves; m < end; ++m) {
        nodesChecked++;
        pos.MakeMove<WhiteToMove>(*m);
        // int score;
        // if (fFoundPv) {
        //     score = -SearchTT<!WhiteToMove>(pos, depth - 1, -alpha - 1, -alpha, nodesChecked, mBack);
        //     if ((score > alpha) && (score < beta)) // Check for failure.
        //         score = -SearchTT<!WhiteToMove>(pos, depth - 1, -beta, -alpha, nodesChecked, mBack);
        // }
        // else {
        //     score = -SearchTT<!WhiteToMove>(pos, depth - 1, -beta, -alpha, nodesChecked, mBack);
        // }
        int score = -SearchTT<!WhiteToMove>(pos, depth - 1, -beta, -alpha, nodesChecked, mBack);
        pos.UnmakeMove<WhiteToMove>(*m);

        if (score > bestScore) {
            bestScore = score;
            bestMove = *m;
        }

        if (score >= beta) {
            transpositions.record(pos, depth, hashfBETA, bestScore, *m);
            //return beta; //fail-hard
            return bestScore; //fail-soft
        }
        if (returnMove) {
            mBack = bestMove;
        }
        if (score > alpha) {
            fFoundPv = true;
            hashf = hashfEXACT;
            alpha = score;
        }

        // if (returnMove) std::cout << ToUci(*m) << ' ' << score << '\n';
   }

   transpositions.record(pos, depth, hashf, bestScore, bestMove);

    if (returnMove) {
        // std::cout << "info func SearchTT "
        std::cout << "info depth " << depth
                  << " score cp " << bestScore
                  << " pv " << ToUci(bestMove) << "\n";
        mBack = bestMove;
        // return bestMove;
        return bestScore;
    }
    //return alpha for fail-hard
    return bestScore;
}

template<bool WhiteToMove>
move Searcher(Position& pos, int maxdepth, bool returnMove = false, int16_t alpha = -INF, int16_t beta = INF){
    
    transpositions.clear();

    int nC = 0;
    move best = 0, bestTest = 0;
    // int16_t score = SearchBase<WhiteToMove>(pos, maxdepth, nC, best, returnMove); //Pure min-max search
    int16_t score = Search<WhiteToMove>(pos, maxdepth, alpha, beta, nC, best, returnMove); //alpha beta pruning
    // int16_t score = SearchPVS<WhiteToMove>(pos, maxdepth, alpha, beta, nC, best, returnMove); // Principal Variation Search
    // int16_t score = SearchTT<WhiteToMove>(pos, maxdepth, alpha, beta, nC, best, returnMove); //Transposition Table alpha-beta pruning
    
    // DEBUG -  CHECK CORRECTNESS FOR DETERMINISTIC EVAL FUNCTIONS
    // std::cout << "nodes checked: " << nC << '\n';
    // if (SearchBase<WhiteToMove>(pos, maxdepth, nC, bestTest, returnMove) != score){ 
    //     std:: cout << "something is fucked up" << '\n';
    // }

    return best;
}
