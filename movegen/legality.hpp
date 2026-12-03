#pragma once

#include "board.hpp"
#include "position.hpp"
#include "attacks.hpp"
#include "magic.hpp"


template<bool WhiteToMove>
static inline bitboard ComputeKingDanger(const Position& pos) {
    bitboard occWithoutKing = pos.AllOccupied ^ pos.Pieces[WhiteToMove ? WhiteKing : BlackKing];

    bitboard danger = 0;

    // Pawns
    bitboard epawns = pos.Pieces[WhiteToMove ? BlackPawn : WhitePawn];
    while (epawns) {
        int sq = PopLSB(epawns);
        danger |= Pawn[WhiteToMove][sq];
    }

    // Knights
    bitboard eknights = pos.Pieces[WhiteToMove ? BlackKnight : WhiteKnight];
    while (eknights) {
        int sq = PopLSB(eknights);
        danger |= Knight[sq];
    }

    // Bishops + queens
    bitboard ebq = pos.Pieces[WhiteToMove ? BlackBishop : WhiteBishop]
                 | pos.Pieces[WhiteToMove ? BlackQueen  : WhiteQueen];
    while (ebq) {
        int sq = PopLSB(ebq);
        danger |= BishopAttacksLookup(sq, occWithoutKing);
    }

    // Rooks + queens
    bitboard erq = pos.Pieces[WhiteToMove ? BlackRook  : WhiteRook]
                 | pos.Pieces[WhiteToMove ? BlackQueen : WhiteQueen];
    while (erq) {
        int sq = PopLSB(erq);
        danger |= RookAttacksLookup(sq, occWithoutKing);
    }

    // Enemy king
    int eksq = __builtin_ctzll(pos.Pieces[WhiteToMove ? BlackKing : WhiteKing]);
    danger |= King[eksq];

    return danger;
}


template <bool WhiteToMove>
static inline bitboard ComputeCheckers(const Position& pos, const int kingSq) {
    bitboard occ = pos.AllOccupied;

    bitboard attackerPawns   = pos.Pieces[WhiteToMove ? BlackPawn   : WhitePawn];
    bitboard attackerKnights = pos.Pieces[WhiteToMove ? BlackKnight : WhiteKnight];
    bitboard attackerBQ      = pos.Pieces[WhiteToMove ? BlackBishop : WhiteBishop]
                             | pos.Pieces[WhiteToMove ? BlackQueen  : WhiteQueen];
    bitboard attackerRQ      = pos.Pieces[WhiteToMove ? BlackRook   : WhiteRook]
                             | pos.Pieces[WhiteToMove ? BlackQueen  : WhiteQueen];

    return  (Pawn[1 ^ WhiteToMove][kingSq]    & attackerPawns)
          | (Knight[kingSq]                   & attackerKnights)
          | (BishopAttacksLookup(kingSq, occ) & attackerBQ)
          | (RookAttacksLookup  (kingSq, occ) & attackerRQ);
}


inline bitboard SquaresBetween[64][64];

inline constexpr void BuildSquaresBetween() {
    for (int a = 0; a < 64; a++)
        for (int b = 0; b < 64; b++) {
            if (a == b) continue;
            int ra = RankOf(a), fa = FileOf(a);
            int rb = RankOf(b), fb = FileOf(b);
            int dr = (rb - ra) > 0 ? 1 : (rb - ra) < 0 ? -1 : 0;
            int df = (fb - fa) > 0 ? 1 : (fb - fa) < 0 ? -1 : 0;
            const int dr_raw = rb - ra;
            const int df_raw = fb - fa;

            const bool aligned =
                ra == rb ||
                fa == fb ||
                dr_raw == df_raw ||
                dr_raw == -df_raw;
            if (!aligned) continue;

            bitboard bb = 0;
            int r = ra + dr, f = fa + df;
            while (r != rb || f != fb) {
                bb |= 1ULL << Square(r, f);
                r += dr; f += df;
            }
            SquaresBetween[a][b] = bb;
        }
}


template<bool IsBishop>
static inline bitboard ScanPinners(const int kingSq, const bitboard us, const bitboard occ, const bitboard enemySliders, bitboard* pinLines) {
    bitboard directAttacks = IsBishop
        ? BishopAttacksLookup(kingSq, occ)
        : RookAttacksLookup  (kingSq, occ);

    bitboard blockers = directAttacks & us;     // our blockers on the slider's rays
    bitboard throughOccupancy = occ ^ blockers; // remove them

    bitboard xrayAttacks = IsBishop
        ? BishopAttacksLookup(kingSq, throughOccupancy)
        : RookAttacksLookup  (kingSq, throughOccupancy);

    bitboard xrayPinners = xrayAttacks & enemySliders & ~directAttacks;

    bitboard pinned = 0;
    while (xrayPinners) {
        int pinnerSq = PopLSB(xrayPinners);
        bitboard between = SquaresBetween[kingSq][pinnerSq];
        bitboard ourBlocker = between & us;
        int pinnedSq = __builtin_ctzll(ourBlocker);
        pinned |= ourBlocker;
        pinLines[pinnedSq] = between | (1ULL << pinnerSq);
    }
    return pinned;
}


template<bool WhiteToMove>
static inline bitboard ComputePins(const Position& pos, const int kingSq, bitboard* pinLines) {
    for (int i = 0; i < 64; i++) pinLines[i] = FullBB;
    bitboard pinned = 0ULL;

    bitboard us  = WhiteToMove ? pos.WhiteOccupied : pos.BlackOccupied;
    bitboard occ = pos.AllOccupied;

    bitboard enemyRQ = pos.Pieces[WhiteToMove ? BlackRook   : WhiteRook]
                     | pos.Pieces[WhiteToMove ? BlackQueen  : WhiteQueen];
    bitboard enemyBQ = pos.Pieces[WhiteToMove ? BlackBishop : WhiteBishop]
                     | pos.Pieces[WhiteToMove ? BlackQueen  : WhiteQueen];

    pinned |= ScanPinners<false>(kingSq, us, occ, enemyRQ, pinLines);
    pinned |= ScanPinners<true> (kingSq, us, occ, enemyBQ, pinLines);

    return pinned;
}