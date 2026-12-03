#pragma once

#include "board.hpp"
#include "magic.hpp"
#include "move.hpp"
#include "position.hpp"
#include "legality.hpp"


static inline void EmitTargets(move*& out, const int from, bitboard targets, const bitboard enemy) {
    while (targets) {
        int to = PopLSB(targets);
        MoveFlag flag = ((1ULL << to) & enemy) != 0 ? Capture : Quiet;
        *out++ = Move(from, to, flag);
    }
}


template<bool WhiteToMove>
static inline void GenKingMoves(const Position& pos, move*& out, const int kingSq, const bitboard kingDanger) {
    bitboard ourPieces = WhiteToMove ? pos.WhiteOccupied : pos.BlackOccupied;
    bitboard enemy     = WhiteToMove ? pos.BlackOccupied : pos.WhiteOccupied;
    bitboard targets = King[kingSq] & ~ourPieces & ~kingDanger;
    EmitTargets(out, kingSq, targets, enemy);
}

template<bool WhiteToMove>
static inline void GenCastlingLegal(const Position& pos, move*& out, const bitboard kingDanger) {
    bitboard occ = pos.AllOccupied;

    if constexpr (WhiteToMove) {
        if (pos.Castling & WhiteKingside
            && (occ & 0x60UL) == 0
            && (kingDanger & 0x70UL) == 0)       // e1, f1, g1 unattacked
            *out++ = Move(4, 6, KingsideCastle);
        if (pos.Castling & WhiteQueenside
            && (occ & 0x0EUL) == 0
            && (kingDanger & 0x1CUL) == 0)
            *out++ = Move(4, 2, QueensideCastle);
    }
    else {
        if (pos.Castling & BlackKingside
            && (occ & 0x6000000000000000UL) == 0
            && (kingDanger & 0x7000000000000000UL) == 0)
            *out++ = Move(60, 62, KingsideCastle);
        if (pos.Castling & BlackQueenside
            && (occ & 0x0E00000000000000UL) == 0
            && (kingDanger & 0x1C00000000000000UL) == 0)
            *out++ = Move(60, 58, QueensideCastle);
    }
}

static inline void EmitPawnLegal(move*& out, bitboard targets, const int deltaFrom, const MoveFlag flag, const bitboard pinned, const bitboard* pinLines) {
    while (targets) {
        int to = PopLSB(targets);
        int from = to + deltaFrom;
        if ( ((1ULL << from) & pinned) == 0 || ((1ULL << to) & pinLines[from]) )
            *out++ = Move(from, to, flag);
    }
}

template<bool capture>
static inline void EmitPromos(move*& out, bitboard targets, const int deltaFrom, const bitboard pinned, const bitboard* pinLines) {
    int baseFlag = capture ? (int)PromoCaptureKnight : (int)PromoteKnight;
    while (targets) {
        int to = PopLSB(targets);
        int from = to + deltaFrom;
        if ( ((1ULL << from) & pinned) == 0 || ((1ULL << to) & pinLines[from]) )
            for (int i = 0; i < 4; i++)
                *out++ = Move(from, to, (MoveFlag)(baseFlag + i));
    }
}

template<bool WhiteToMove>
static inline void TryEpMove(const Position& pos, move*& out, const int from, const int to, const int kingSq, const int checkers) {
    int capturedPawnSq = WhiteToMove ? to - 8 : to + 8;

    // If we're in single check, the ep capture is only legal when it removes
    // the lone checker.  Double check was filtered out before we got here.
    int numCheckers = __builtin_popcountll(checkers);
    if (numCheckers == 1 && (checkers & (1ULL << capturedPawnSq)) == 0)
        return;

    bitboard simOcc = pos.AllOccupied
                    ^ (1ULL << from)
                    ^ (1ULL << to)
                    ^ (1ULL << capturedPawnSq);

    bitboard enemyRQ = pos.Pieces[!WhiteToMove ? WhiteRook  : BlackRook]
                     | pos.Pieces[!WhiteToMove ? WhiteQueen : BlackQueen];
    bitboard enemyBQ = pos.Pieces[!WhiteToMove ? WhiteBishop : BlackBishop]
                     | pos.Pieces[!WhiteToMove ? WhiteQueen  : BlackQueen];

    bool kingAttacked = (RookAttacksLookup  (kingSq, simOcc) & enemyRQ) != 0
                     || (BishopAttacksLookup(kingSq, simOcc) & enemyBQ) != 0;

    if (!kingAttacked)
        *out++ = Move(from, to, EnPassant);
}

template<bool WhiteToMove>
static inline void GenEnPassant(const Position& pos, move*& out, const int kingSq, const bitboard checkers) {
    int ep = pos.EpSquare;
    bitboard epBB = 1ULL << ep;

    bitboard pawns = pos.Pieces[WhiteToMove ? WhitePawn : BlackPawn];
    bitboard capE = (WhiteToMove ? ShiftNE(pawns) : ShiftSE(pawns)) & epBB;
    bitboard capW = (WhiteToMove ? ShiftNW(pawns) : ShiftSW(pawns)) & epBB;

    int dCapE = WhiteToMove ? -9 : +7;
    int dCapW = WhiteToMove ? -7 : +9;

    if (capE) TryEpMove<WhiteToMove>(pos, out, ep + dCapE, ep, kingSq, checkers);
    if (capW) TryEpMove<WhiteToMove>(pos, out, ep + dCapW, ep, kingSq, checkers);
}

template<bool WhiteToMove>
static inline void GenPawnsLegal(const Position& pos, move*& out, const bitboard checkMask, const bitboard pinned, const bitboard* pinLines, const bitboard checkers) {
    bitboard pawns = pos.Pieces[WhiteToMove ? WhitePawn : BlackPawn];
    bitboard empty = ~pos.AllOccupied;
    bitboard enemy = WhiteToMove ? pos.BlackOccupied : pos.WhiteOccupied;

    int dPush = WhiteToMove ? -8 : +8;
    int dCapE = WhiteToMove ? -9 : +7;
    int dCapW = WhiteToMove ? -7 : +9;
    bitboard promoRank = WhiteToMove ? Rank8 : Rank1;
    bitboard startRank3 = WhiteToMove ? Rank3 : Rank6;

    bitboard singles = (WhiteToMove ? ShiftN(pawns) : ShiftS(pawns)) & empty;
    bitboard doubles = (WhiteToMove ? ShiftN(singles & startRank3) : ShiftS(singles & startRank3)) & empty & checkMask;
    bitboard capE    = (WhiteToMove ? ShiftNE(pawns) : ShiftSE(pawns)) & enemy & checkMask;
    bitboard capW    = (WhiteToMove ? ShiftNW(pawns) : ShiftSW(pawns)) & enemy & checkMask;

    // checkmask was not applied earlier because singles is used to compute doubles
    // double pushing a pawn may be legal, while single push is not
    singles &= checkMask;

    EmitPawnLegal(out, singles & ~promoRank, dPush,     Quiet,          pinned, pinLines);
    EmitPawnLegal(out, doubles,              2 * dPush, DoublePawnPush, pinned, pinLines);
    EmitPawnLegal(out, capE & ~promoRank,    dCapE,     Capture,        pinned, pinLines);
    EmitPawnLegal(out, capW & ~promoRank,    dCapW,     Capture,        pinned, pinLines);
    EmitPromos<false>(out, singles &  promoRank, dPush, pinned, pinLines);
    EmitPromos<true> (out, capE &  promoRank,    dCapE, pinned, pinLines);
    EmitPromos<true> (out, capW &  promoRank,    dCapW, pinned, pinLines);

    // En passant — special legality check
    // en passant removes 2 pieces from one rank which may be a discovered check
    if (pos.EpSquare >= 0) {
        int kingSq = __builtin_ctzll(pos.Pieces[WhiteToMove ? WhiteKing : BlackKing]);
        GenEnPassant<WhiteToMove>(pos, out, kingSq, checkers);
    }
}

template<bool WhiteToMove>
static inline void GenKnightsLegal(const Position& pos, move*& out, const bitboard checkMask, const bitboard pinned) {
    bitboard ourPieces = WhiteToMove ? pos.WhiteOccupied : pos.BlackOccupied;
    bitboard enemy     = WhiteToMove ? pos.BlackOccupied : pos.WhiteOccupied;

    bitboard knights = pos.Pieces[WhiteToMove ? WhiteKnight : BlackKnight] & ~pinned;
    while (knights) {
        int from = PopLSB(knights);
        bitboard attacks = Knight[from] & ~ourPieces & checkMask;
        EmitTargets(out, from, attacks, enemy);
    }
}

static inline void EmitDiagonal(move*& out, bitboard pieces, const bitboard ourPieces, const bitboard enemy, const bitboard occ, const bitboard checkMask, const bitboard pinned, const bitboard* pinLines) {
    while (pieces) {
        int from = PopLSB(pieces);
        bitboard attacks = BishopAttacksLookup(from, occ) & ~ourPieces & checkMask;
        if ((1ULL << from) & pinned)
            attacks &= pinLines[from];      // pinned: restrict to pin line
        EmitTargets(out, from, attacks, enemy);
    }
}

static inline void EmitOrthogonal(move*& out, bitboard pieces, const bitboard ourPieces, const bitboard enemy, const bitboard occ, const bitboard checkMask, const bitboard pinned, const bitboard* pinLines) {
    while (pieces) {
        int from = PopLSB(pieces);
        bitboard attacks = RookAttacksLookup(from, occ) & ~ourPieces & checkMask;
        if ((1ULL << from) & pinned)
            attacks &= pinLines[from];      // pinned: restrict to pin line
        EmitTargets(out, from, attacks, enemy);
    }
}

template<bool WhiteToMove>
static inline void GenSlidersLegal(const Position& pos, move*& out, bitboard checkMask, bitboard pinned, bitboard* pinLines) {
    bitboard ourPieces = WhiteToMove ? pos.WhiteOccupied : pos.BlackOccupied;
    bitboard enemy     = WhiteToMove ? pos.BlackOccupied : pos.WhiteOccupied;
    bitboard occ = pos.AllOccupied;

    Piece bishop = WhiteToMove ? WhiteBishop : BlackBishop;
    Piece rook   = WhiteToMove ? WhiteRook   : BlackRook;
    Piece queen  = WhiteToMove ? WhiteQueen  : BlackQueen;

    EmitDiagonal(out, pos.Pieces[bishop] | pos.Pieces[queen], ourPieces, enemy, occ, checkMask, pinned, pinLines);
    EmitOrthogonal(out, pos.Pieces[rook] | pos.Pieces[queen], ourPieces, enemy, occ, checkMask, pinned, pinLines);
}

template <bool WhiteToMove>
static inline move* Generate(Position& pos, move* out) {
    int kingSq   = __builtin_ctzll(pos.Pieces[WhiteToMove ? WhiteKing : BlackKing]);

    pos.kingDanger = ComputeKingDanger<WhiteToMove>(pos);
    pos.checkers   = ComputeCheckers<WhiteToMove>(pos, kingSq);

    // King moves: always allowed, just avoid danger and own pieces.
    GenKingMoves<WhiteToMove>(pos, out, kingSq, pos.kingDanger);

    int numCheckers = __builtin_popcountll(pos.checkers);
    if (numCheckers >= 2)
        return out;   // double check — king moves only

    bitboard pinLines[64];
    pos.pinned = ComputePins<WhiteToMove>(pos, kingSq, pinLines);

    // checkMask: squares a non-king piece is allowed to *land* on.
    //   not in check - everywhere
    //   single check - checker's square (for capture) & squares between king and checker (for block)
    bitboard checkMask = FullBB;
    if (numCheckers == 1) {
        int checkerSq = __builtin_ctzll(pos.checkers);
        checkMask = pos.checkers | SquaresBetween[kingSq][checkerSq];
    }
    else // 0 checkers
        GenCastlingLegal<WhiteToMove>(pos, out, pos.kingDanger);

    GenPawnsLegal  <WhiteToMove>(pos, out, checkMask, pos.pinned, pinLines, pos.checkers);
    GenKnightsLegal<WhiteToMove>(pos, out, checkMask, pos.pinned);
    GenSlidersLegal<WhiteToMove>(pos, out, checkMask, pos.pinned, pinLines);
    
    return out;
}