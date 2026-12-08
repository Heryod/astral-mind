#pragma once

#include "board.hpp"


// [square] - bitboard of squares attacked
inline bitboard Knight[64];
inline bitboard King[64];
// [colour, square] - bitboard of squares attacked by colour
inline bitboard Pawn[2][64];


inline constexpr bitboard KnightAttacksOf(bitboard knights) {
    bitboard l1 = (knights >> 1) & NotH;
    bitboard l2 = (knights >> 2) & NotGH;
    bitboard r1 = (knights << 1) & NotA;
    bitboard r2 = (knights << 2) & NotAB;
    bitboard h1 = l1 | r1;
    bitboard h2 = l2 | r2;
    return (h1 << 16) | (h1 >> 16) | (h2 << 8) | (h2 >> 8);
}

inline constexpr void InitKnight() {
    for (int sq = 0; sq < 64; sq++)
        Knight[sq] = KnightAttacksOf(1ULL << sq);
}


inline constexpr bitboard KingAttacksOf(bitboard k) {
    bitboard horiz = ShiftE(k) | ShiftW(k);
    k |= horiz;
    return horiz | ShiftN(k) | ShiftS(k);
}

inline void InitKing() {
    for (int sq = 0; sq < 64; sq++)
        King[sq] = KingAttacksOf(1ULL << sq);
}


inline void InitPawn() {
    for (int sq = 0; sq < 64; sq++) {
        bitboard b = 1ULL << sq;
        Pawn[0][sq] = ShiftNE(b) | ShiftNW(b);   // white
        Pawn[1][sq] = ShiftSE(b) | ShiftSW(b);   // black
    }
}
