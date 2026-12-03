#include "movegen/position.hpp"


constexpr int16_t pieceScore[5] = {10, 30, 33, 50, 90};


inline int16_t eval(Position& pos) {
    int whiteMaterial = 0, blackMaterial = 0;
    for (int i=0; i<5; i++) {
        whiteMaterial += __builtin_popcountll(pos.Pieces[i]) * pieceScore[i];
        whiteMaterial += __builtin_popcountll(pos.Pieces[6+i]) * pieceScore[i];
    }

    int eval = whiteMaterial - blackMaterial;

    int perspective = pos.WhiteToMove ? 1 : -1;
    return eval * perspective;
}