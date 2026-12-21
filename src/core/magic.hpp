#pragma once

#include "board.hpp"

#include <immintrin.h>


inline bitboard RookMasks[64];
inline bitboard BishopMasks[64];


inline void InitRookMasks() {
    for (int sq = 0; sq < 64; sq++) {
        bitboard m = 0;
        int r = RankOf(sq), f = FileOf(sq);
        for (int rr = r + 1; rr <= 6; rr++) m |= 1ULL << Square(rr, f);
        for (int rr = r - 1; rr >= 1; rr--) m |= 1ULL << Square(rr, f);
        for (int ff = f + 1; ff <= 6; ff++) m |= 1ULL << Square(r, ff);
        for (int ff = f - 1; ff >= 1; ff--) m |= 1ULL << Square(r, ff);
        RookMasks[sq] = m;
    }
}

inline void InitBishopMasks() {
    for (int sq = 0; sq < 64; sq++) {
        bitboard m = 0;
        int r = RankOf(sq), f = FileOf(sq);
        for (int rr = r+1, ff = f+1; rr <= 6 && ff <= 6; rr++, ff++) m |= 1ULL << Square(rr, ff);
        for (int rr = r+1, ff = f-1; rr <= 6 && ff >= 1; rr++, ff--) m |= 1ULL << Square(rr, ff);
        for (int rr = r-1, ff = f+1; rr >= 1 && ff <= 6; rr--, ff++) m |= 1ULL << Square(rr, ff);
        for (int rr = r-1, ff = f-1; rr >= 1 && ff >= 1; rr--, ff--) m |= 1ULL << Square(rr, ff);
        BishopMasks[sq] = m;
    }
}


enum Direction: int { N, NE, E, SE, S, SW, W, NW };

// [direction, square] — ray from sq in dir, excluding sq itself, to the board edge
inline bitboard Ray[8][64];

inline void InitRays() {
    int dr[] = {  1,  1,  0, -1, -1, -1,  0,  1 };  // rank delta
    int df[] = {  0,  1,  1,  1,  0, -1, -1, -1 };  // file delta

    for (int dir = 0; dir < 8; dir++) {
        for (int sq = 0; sq < 64; sq++) {
            uint8_t r = RankOf(sq), f = FileOf(sq);
            bitboard ray = 0;
            while (true) {
                r += dr[dir];
                f += df[dir];
                if (r > 7 || f > 7) break;
                ray |= 1ULL << Square(r, f);
            }
            Ray[dir][sq] = ray;
        }
    }
}


inline bitboard RookTable[64*4096];
inline bitboard BishopTable[64*512];

// Direction-increasing (N, NE, E, NW) — first blocker is the LSB
inline constexpr bitboard PositiveRay(int sq, int dir, bitboard occ) {
    bitboard a = Ray[dir][sq];
    bitboard blockers = a & occ;
    if (blockers != 0) 
        a ^= Ray[dir][__builtin_ctzll(blockers)];
    return a;
}

// Direction-decreasing (S, SE, W, SW) — first blocker is the MSB
inline constexpr bitboard NegativeRay(int sq, int dir, bitboard occ) {
    bitboard a = Ray[dir][sq];
    bitboard blockers = a & occ;
    if (blockers != 0)
        a ^= Ray[dir][63 - __builtin_clzll(blockers)];
    return a;
}

inline constexpr bitboard RookAttacks(int sq, bitboard occ) {
    return PositiveRay(sq, N,  occ)
         | NegativeRay(sq, S,  occ)
         | PositiveRay(sq, E, occ)
         | NegativeRay(sq, W,  occ);
}

inline constexpr bitboard BishopAttacks(int sq, bitboard occ) {
    return PositiveRay(sq, NE, occ)
         | NegativeRay(sq, SE, occ)
         | PositiveRay(sq, NW, occ)
         | NegativeRay(sq, SW, occ);
}


inline constexpr void BuildTable(int sq, bitboard mask, int bits, bool isBishop) {
    int n = 1 << bits;
    int offset = isBishop ? (512 * sq) : (4096 * sq);
    for (int idx = 0; idx < n; idx++) {
        bitboard occ = _pdep_u64(idx, mask);
        bitboard attack = isBishop
            ? BishopAttacks(sq, occ)
            : RookAttacks  (sq, occ);
        if (isBishop) BishopTable[offset+idx] = attack;
        else          RookTable[offset+idx]   = attack;
    }
}

inline void InitMagic() {
    for (int sq = 0; sq < 64; sq++) {
        int rbits = __builtin_popcountll(RookMasks[sq]);
        int bbits = __builtin_popcountll(BishopMasks[sq]);

        BuildTable(sq, RookMasks[sq],   rbits, false);
        BuildTable(sq, BishopMasks[sq], bbits, true);
    }
}

inline bitboard RookAttacksLookup(int sq, bitboard occ) {
    bitboard idx = _pext_u64(occ, RookMasks[sq]);
    return RookTable[(4096 * sq) + idx];
}

inline bitboard BishopAttacksLookup(int sq, bitboard occ) {
    bitboard idx = _pext_u64(occ, BishopMasks[sq]);
    return BishopTable[(512 * sq) + idx];
}