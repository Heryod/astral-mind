#pragma once

#include <cstdint>


using bitboard = uint64_t;


// Little-Endian Rank-File (LERF)

// 56 57 58 59 60 61 62 63    8th rank
// 48 49 50 51 52 53 54 55    7th
// 40 41 42 43 44 45 46 47    6th
// 32 33 34 35 36 37 38 39    5th
// 24 25 26 27 28 29 30 31    4th
// 16 17 18 19 20 21 22 23    3rd
//  8  9 10 11 12 13 14 15    2nd
//  0  1  2  3  4  5  6  7    1st
//  a  b  c  d  e  f  g  h file


#define FileA 0x0101010101010101
#define FileB 0x0202020202020202
#define FileG 0x4040404040404040
#define FileH 0x8080808080808080
#define NotA  ~FileA
#define NotH  ~FileH
#define NotAB ~(FileA | FileB)
#define NotGH ~(FileG | FileH)

#define Rank1 0x00000000000000FF
#define Rank2 0x000000000000FF00
#define Rank3 0x0000000000FF0000
#define Rank4 0x00000000FF000000
#define Rank5 0x000000FF00000000
#define Rank6 0x0000FF0000000000
#define Rank7 0x00FF000000000000
#define Rank8 0xFF00000000000000

#define FullBB 0xFFFFFFFFFFFFFFFF

static inline constexpr int Square(const int rank, const int file) { return rank * 8 + file; }
static inline constexpr int FileOf(const int sq)                   { return sq & 7; }
static inline constexpr int RankOf(const int sq)                   { return sq >> 3; }

static inline constexpr bitboard ShiftN (bitboard b) { return  b << 8; }
static inline constexpr bitboard ShiftS (bitboard b) { return  b >> 8; }
static inline constexpr bitboard ShiftE (bitboard b) { return (b << 1) & NotA; }
static inline constexpr bitboard ShiftW (bitboard b) { return (b >> 1) & NotH; }
static inline constexpr bitboard ShiftNE(bitboard b) { return (b << 9) & NotA; }
static inline constexpr bitboard ShiftNW(bitboard b) { return (b << 7) & NotH; }
static inline constexpr bitboard ShiftSE(bitboard b) { return (b >> 7) & NotA; }
static inline constexpr bitboard ShiftSW(bitboard b) { return (b >> 9) & NotH; }

static inline constexpr int PopLSB(bitboard& bb) {
    int sq = __builtin_ctzll(bb);
    bb &= bb - 1;
    return sq;
}