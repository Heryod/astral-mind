#include "core/board.hpp"
#include "core/position.hpp"
#include <cstdint>


// Piece-SQuare Tables
constexpr int16_t PSQT[7][64] = {
    // [0] Pawn
    {   0,   0,   0,   0,   0,   0,   0,   0,
       50,  50,  50,  50,  50,  50,  50,  50,
       10,  10,  20,  30,  30,  20,  10,  10,
        5,   5,  10,  25,  25,  10,   5,   5,
        0,   0,   0,  20,  20,   0,   0,   0,
        5,  -5, -10,   0,   0, -10,  -5,   5,
        5,  10,  10, -20, -20,  10,  10,   5,
        0,   0,   0,   0,   0,   0,   0,   0,
    },
    // [1] Knight
    {-50, -40, -30, -30, -30, -30, -40, -50,
     -40, -20,   0,   0,   0,   0, -20, -40,
     -30,   0,  10,  15,  15,  10,   0, -30,
     -30,   5,  15,  20,  20,  15,   5, -30,
     -30,   0,  15,  20,  20,  15,   0, -30,
     -30,   5,  10,  15,  15,  10,   5, -30,
     -40, -20,   0,   5,   5,   0, -20, -40,
     -50, -40, -30, -30, -30, -30, -40, -50,
    },
    // [2] Bishop
    {-20, -10, -10, -10, -10, -10, -10, -20,
     -10,   0,   0,   0,   0,   0,   0, -10,
     -10,   0,   5,  10,  10,   5,   0, -10,
     -10,   5,   5,  10,  10,   5,   5, -10,
     -10,   0,  10,  10,  10,  10,   0, -10,
     -10,  10,  10,  10,  10,  10,  10, -10,
     -10,   5,   0,   0,   0,   0,   5, -10,
     -20, -10, -10, -10, -10, -10, -10, -20,
    },
    // [3] Rook
    {  0,   0,   0,   0,   0,   0,   0,   0,
       5,  10,  10,  10,  10,  10,  10,   5,
      -5,   0,   0,   0,   0,   0,   0,  -5,
       0,   0,   0,   0,   0,   0,   0,   0,
       0,   0,   0,   0,   0,   0,   0,   0,
      -5,   0,   0,   0,   0,   0,   0,  -5,
       0,   0,   0,  -5,  -5,   0,   0,   0,
       0,   0,   0,  -5,   0,   0,   0,   0,
    },
    // [4] Queen
    {-20, -10, -10,  -5,  -5, -10, -10, -20,
     -10,   0,   0,   0,   0,   0,   0, -10,
     -10,   0,   5,   5,   5,   5,   0, -10,
      -5,   0,   5,   5,   5,   5,   0,  -5,
       0,   0,   5,   5,   5,   5,   0,  -5,
     -10,   5,   5,   5,   5,   5,   0, -10,
     -10,   0,   5,   0,   0,   0,   0, -10,
     -20, -10, -10,  -5,  -5, -10, -10, -20,
    },
    // [5] King middle game
    {-30, -40, -40, -50, -50, -40, -40, -30,
     -30, -40, -40, -50, -50, -40, -40, -30,
     -30, -40, -40, -50, -50, -40, -40, -30,
     -30, -40, -40, -50, -50, -40, -40, -30,
     -20, -30, -30, -40, -40, -30, -30, -20,
     -10, -20, -20, -20, -20, -20, -20, -10,
      20,  20,   0,   0,   0,   0,  20,  20,
      20,  30,  10,   0,   0,  10,  30,  20,
    },
    // [6] King end game
    {-50, -40, -30, -20, -20, -30, -40, -50,
     -30, -20, -10,   0,   0, -10, -20, -30,
     -30, -10,  20,  30,  30,  20, -10, -30,
     -30, -10,  30,  40,  40,  30, -10, -30,
     -30, -10,  30,  40,  40,  30, -10, -30,
     -30, -10,  20,  30,  30,  20, -10, -30,
     -30, -30,   0,   0,   0,   0, -30, -30,
     -50, -30, -30, -30, -30, -30, -30, -50,
    }
};


constexpr int16_t material[5] = {100, 300, 330, 500, 900};


// game phase
// TODO: optimise below weights
constexpr int16_t piecePhase[5] = {0, 1, 1, 2, 4}; // pawn, knight, bishop, rook, queen 
constexpr int16_t TotalPhase = piecePhase[0]*16
                             + piecePhase[1]*4
                             + piecePhase[2]*4
                             + piecePhase[3]*4
                             + piecePhase[4]*2;


template <bool WhiteToMove>
inline int16_t eval(Position& pos) {
    int mgWhite = 0, mgBlack = 0;
    int egWhite = 0, egBlack = 0;
    int materialWhite = 0, materialBlack = 0;
    int phase = TotalPhase;

    for (int i=0; i<5; i++) {
        bitboard whiteBB = pos.Pieces[i];
        bitboard blackBB = pos.Pieces[6 + i];

        materialWhite += __builtin_popcountll(whiteBB) * material[i];
        materialBlack += __builtin_popcountll(blackBB) * material[i];

        phase -= (__builtin_popcountll(whiteBB) + __builtin_popcountll(blackBB)) * piecePhase[i];

        while (whiteBB) {
            int sq = PopLSB(whiteBB);
            mgWhite += PSQT[i][sq];
        }

        while (blackBB) {
            int sq = PopLSB(blackBB);
            mgBlack += PSQT[i][sq ^ 56];
        }
    }

    egWhite = mgWhite; egBlack = mgBlack;

    bitboard whiteKingBB = pos.Pieces[5];
    bitboard blackKingBB = pos.Pieces[11];

    int sq = PopLSB(whiteKingBB);
    mgWhite += PSQT[5][sq];
    egWhite += PSQT[6][sq];

    sq = PopLSB(blackKingBB);
    mgBlack += PSQT[5][sq ^ 56];
    egBlack += PSQT[6][sq ^ 56];

    // normalize phase
    phase = (phase * 256 + (TotalPhase / 2)) / TotalPhase;

    if constexpr (WhiteToMove) {
        int opening = mgWhite - mgBlack;
        int endgame = egWhite - egBlack;
        return ((opening * (256 - phase)) + (endgame * phase)) / 256 + (materialWhite - materialBlack);
    }
    else {
        int opening = mgBlack - mgWhite;
        int endgame = egBlack - egWhite;
        return ((opening * (256 - phase)) + (endgame * phase)) / 256 + (materialBlack - materialWhite);
    }
}