#include "core/position.hpp"


constexpr int16_t pieceScore[5] = {10, 30, 33, 50, 90};

constexpr int16_t SquarePoint[5][64] = {
    // Pawn
    {
         0,   0,   0,   0,   0,   0,   0,   0,
        50,  50,  50,  50,  50,  50,  50,  50,
        10,  10,  20,  30,  30,  20,  10,  10,
         5,   5,  10,  25,  25,  10,   5,   5,
         0,   0,   0,  20,  20,   0,   0,   0,
         5,  -5, -10,   0,   0, -10,  -5,   5,
         5,  10,  10, -20, -20,  10,  10,   5,
         0,   0,   0,   0,   0,   0,   0,   0
    },
    // Knight
    {
        -50, -40, -30, -30, -30, -30, -40, -50,
        -40, -20,   0,   0,   0,   0, -20, -40,
        -30,   0,  10,  15,  15,  10,   0, -30,
        -30,   5,  15,  20,  20,  15,   5, -30,
        -30,   0,  15,  20,  20,  15,   0, -30,
        -30,   5,  10,  15,  15,  10,   5, -30,
        -40, -20,   0,   5,   5,   0, -20, -40,
        -50, -40, -30, -30, -30, -30, -40, -50
    },
    // Bishop
    {
        -20, -10, -10, -10, -10, -10, -10, -20,
        -10,   0,   0,   0,   0,   0,   0, -10,
        -10,   0,   5,  10,  10,   5,   0, -10,
        -10,   5,   5,  10,  10,   5,   5, -10,
        -10,   0,  10,  10,  10,  10,   0, -10,
        -10,  10,  10,  10,  10,  10,  10, -10,
        -10,   5,   0,   0,   0,   0,   5, -10,
        -20, -10, -10, -10, -10, -10, -10, -20
    },
    // Rook
    {
         0,   0,   0,   0,   0,   0,   0,   0,
         5,  10,  10,  10,  10,  10,  10,   5,
        -5,   0,   0,   0,   0,   0,   0,  -5,
        -5,   0,   0,   0,   0,   0,   0,  -5,
        -5,   0,   0,   0,   0,   0,   0,  -5,
        -5,   0,   0,   0,   0,   0,   0,  -5,
        -5,   0,   0,   0,   0,   0,   0,  -5,
         0,   0,   0,   5,   5,   0,   0,   0
    },
    // Queen
    {
        -20, -10, -10,  -5,  -5, -10, -10, -20,
        -10,   0,   0,   0,   0,   0,   0, -10,
        -10,   0,   5,   5,   5,   5,   0, -10,
         -5,   0,   5,   5,   5,   5,   0,  -5,
          0,   0,   5,   5,   5,   5,   0,  -5,
        -10,   5,   5,   5,   5,   5,   0, -10,
        -10,   0,   5,   0,   0,   0,   0, -10,
        -20, -10, -10,  -5,  -5, -10, -10, -20
    }
};

// [0] = Middlegame king, [1] = Endgame king
constexpr int16_t KingSquare[2][64] = {
    {
        -30, -40, -40, -50, -50, -40, -40, -30,
        -30, -40, -40, -50, -50, -40, -40, -30,
        -30, -40, -40, -50, -50, -40, -40, -30,
        -30, -40, -40, -50, -50, -40, -40, -30,
        -20, -30, -30, -40, -40, -30, -30, -20,
        -10, -20, -20, -20, -20, -20, -20, -10,
         20,  20,   0,   0,   0,   0,  20,  20,
         20,  30,  10,   0,   0,  10,  30,  20
    },
    {
        -50, -40, -30, -20, -20, -30, -40, -50,
        -30, -20, -10,   0,   0, -10, -20, -30,
        -30, -10,  20,  30,  30,  20, -10, -30,
        -30, -10,  30,  40,  40,  30, -10, -30,
        -30, -10,  30,  40,  40,  30, -10, -30,
        -30, -10,  20,  30,  30,  20, -10, -30,
        -30, -30,   0,   0,   0,   0, -30, -30,
        -50, -30, -30, -30, -30, -30, -30, -50
    }
};

template<bool White>
constexpr inline int kingPoints(Position& pos, bool endgame) {
    bitboard kb = pos.Pieces[White? WhiteKing : BlackKing];
    if (!kb) return 0;
    int sq = White ? sq : (sq ^ 56);
    return KingSquare[endgame][sq] * endgame;
}


constexpr int ENDGAME_NON_PAWN_THRESHOLD = 140;


inline int16_t evalMaterial(Position& pos) {
    int whiteMaterial = 0, blackMaterial = 0;
    for (int i=0; i<5; i++) {
        whiteMaterial += __builtin_popcountll(pos.Pieces[i]) * pieceScore[i];
        blackMaterial += __builtin_popcountll(pos.Pieces[6+i]) * pieceScore[i];
    }

    int eval = whiteMaterial - blackMaterial;

    int perspective = pos.WhiteToMove ? 1 : -1;
    return eval * perspective;
}


inline int16_t eval(Position& pos) {
    int whiteMaterial = 0, blackMaterial = 0;

    long long whiteNonPawn = 0, blackNonPawn = 0;

    for (int p = 1; p <= 4; ++p) {
        whiteNonPawn += __builtin_popcountll(pos.Pieces[p]) * pieceScore[p];
        blackNonPawn += __builtin_popcountll(pos.Pieces[6 + p]) * pieceScore[p];
    }

    bool endgame = (whiteNonPawn + blackNonPawn) <= ENDGAME_NON_PAWN_THRESHOLD;


    for (int i=0; i<5; i++) {
        bitboard cpbb = pos.Pieces[i];
        size_t j;
        for (j = 0; j < __builtin_popcountll(pos.Pieces[i]); j++) {
            int sq = PopLSB(cpbb);
            whiteMaterial += SquarePoint[i][sq] * pieceScore[i];
        }

        cpbb = pos.Pieces[6 + j];
        for (j = 0; j < __builtin_popcountll(pos.Pieces[6+i]); j++) {
            int sq = 63 - PopLSB(cpbb);
            whiteMaterial += SquarePoint[i][sq] * pieceScore[i];
        }

        //whiteMaterial += __builtin_popcountll(pos.Pieces[i]) * pieceScore[i];
        //blackMaterial += __builtin_popcountll(pos.Pieces[6+i]) * pieceScore[i];
    }
    int eval = (whiteMaterial - blackMaterial) +
        (kingPoints<true>(pos, endgame) - kingPoints<false>(pos, endgame));

    int perspective = pos.WhiteToMove ? 1 : -1;
    return eval * perspective;
}