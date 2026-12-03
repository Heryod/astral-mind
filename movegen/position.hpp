#pragma once

#include "board.hpp"
#include "move.hpp"

#include <cstdint>
#include <random>


using piece    = uint8_t;
using castling = uint8_t;


enum Piece : piece {
    WhitePawn, WhiteKnight, WhiteBishop, WhiteRook, WhiteQueen, WhiteKing,
    BlackPawn, BlackKnight, BlackBishop, BlackRook, BlackQueen, BlackKing,
    NoPiece,
};


enum CastlingRights : castling {
    NoCastling     = 0,
    WhiteKingside  = 1,
    WhiteQueenside = 2,
    BlackKingside  = 4,
    BlackQueenside = 8,
};


inline castling CastlingRightsMask[64];

inline void BuildCastlingMask() {
    for (int i = 0; i < 64; i++)
        CastlingRightsMask[i] = 0xF;   // all bits set = no change

    // White rooks
    CastlingRightsMask[0]  &= ~WhiteQueenside;   // a1
    CastlingRightsMask[7]  &= ~WhiteKingside;    // h1
    // White king
    CastlingRightsMask[4]  &= ~(WhiteKingside | WhiteQueenside); // e1
    // Black rooks
    CastlingRightsMask[56] &= ~BlackQueenside;   // a8
    CastlingRightsMask[63] &= ~BlackKingside;    // h8
    // Black king
    CastlingRightsMask[60] &= ~(BlackKingside | BlackQueenside); // e8
}


constexpr uint64_t ZOBRIST_SEED = 15022007ULL;
inline std::mt19937_64 rng(ZOBRIST_SEED);

inline bitboard PieceHash[12][64];
inline bitboard SideHash;
inline bitboard CastlingHash[16];
inline bitboard EpHash[8];

inline void initHash()
{
    for (int p=0; p<12; p++)
        for (int sq=0; sq<64; sq++)
            PieceHash[p][sq] = rng();
    SideHash = rng();
    for (int c=0; c<16; c++) CastlingHash[c] = rng();
    for (int f=0; f<8; f++) EpHash[f] = rng();
}


struct UndoInfo
{
    castling Castling;
    int      EpSquare;
    int      HalfmoveClock;
    piece    Captured;              // NoPiece for non-captures
    bitboard Hash;                  // Cheaper to restore than update
    int      LastIrreversiblePLY;
};


struct Position {
    // 12 bitboards, indexed by Piece (0..11)
    bitboard Pieces[12];

    // 8×8 mailbox — garbage on empty squares (its just a cache for occupied squares)
    piece Squares[64];

    // Aggregate occupancy, kept in sync with Pieces
    bitboard WhiteOccupied, BlackOccupied, AllOccupied;

    bool WhiteToMove;

    // Irreversible state
    castling Castling;
    int      EpSquare;        // -1 if none
    int      HalfmoveClock;
    int      FullmoveNumber;
    bitboard Hash;

    UndoInfo _undoStack[1024];
    int ply;

    int LastIrreversiblePLY; // used for 3-fold repetition search

    // calculated each time during movegen
    bitboard kingDanger, checkers, pinned;


    bitboard ZobristHash()
    {
        bitboard hash = 0ULL;
        for (int p = 0; p < 12; p++) {
            hash ^= HashBB(Pieces[p], p);
        }
        if (WhiteToMove) hash ^= SideHash;
        hash ^= CastlingHash[Castling];
        if (EpSquare >= 0) hash ^= EpHash[FileOf(EpSquare)];
        return hash;
    }

    bitboard HashBB(bitboard bb, int p)
    {
        bitboard hash = 0ULL;
        while (bb) {
            int sq = PopLSB(bb);
            hash ^= PieceHash[p][sq];
        }
        return hash;
    }


    template<bool WhiteMoving>
    void MakeMove(const move m)
    {
        int from = From(m);
        int to   = To(m);
        piece moving = Squares[from];

        bitboard fromTo = (1ULL << from) | (1ULL << to);

        piece captured = IsEnPassant(m)
            ? (WhiteMoving ? BlackPawn : WhitePawn)
            : Squares[to];

        // Save irreversible state
        _undoStack[ply++] = UndoInfo
        {
            Castling,
            EpSquare,
            HalfmoveClock,
            captured,
            Hash,
            LastIrreversiblePLY
        };

        // Update castling rights based on from/to squares
        castling NewCastling = Castling & CastlingRightsMask[from] & CastlingRightsMask[to];
        if (NewCastling != Castling)
        {
            Hash ^= CastlingHash[Castling];
            Castling = NewCastling;
            Hash ^= CastlingHash[Castling];
            LastIrreversiblePLY = ply;
        }

        // reset ep square
        if (EpSquare >= 0)
        {
            Hash ^= EpHash[FileOf(EpSquare)];
            EpSquare = -1;
        }

        switch (Flag(m))
        {
            case Quiet:
                // move the piece
                Pieces[moving] ^= fromTo;
                Squares[to]   = moving;
                // update occupancy
                if constexpr (WhiteMoving) WhiteOccupied ^= fromTo;
                else                       BlackOccupied ^= fromTo;
                AllOccupied ^= fromTo;
                // update hash
                Hash ^= PieceHash[moving][from] ^ PieceHash[moving][to];
                // update halfmove clock
                if constexpr (WhiteMoving)
                {
                    if (moving == WhitePawn) { HalfmoveClock = 0; LastIrreversiblePLY = ply; }
                    else                       HalfmoveClock++;
                } else {
                    if (moving == BlackPawn) { HalfmoveClock = 0; LastIrreversiblePLY = ply; }
                    else                       HalfmoveClock++;
                }
                break;
            case DoublePawnPush:
                // move the piece
                Pieces[moving] ^= fromTo;
                Squares[to]   = moving;
                // update occupancy
                if constexpr (WhiteMoving) WhiteOccupied ^= fromTo;
                else                       BlackOccupied ^= fromTo;
                AllOccupied ^= fromTo;
                // update halfmove clock
                HalfmoveClock = 0;
                LastIrreversiblePLY = ply;
                // store ep square
                EpSquare = WhiteMoving ? to - 8 : to + 8;
                // update hash
                Hash ^= PieceHash[moving][from] ^ PieceHash[moving][to];
                Hash ^= EpHash[FileOf(EpSquare)];
                break;
            case KingsideCastle:
                // move the king
                Pieces[moving] ^= fromTo;
                Squares[to]   = moving;
                // update hash
                Hash ^= PieceHash[moving][from] ^ PieceHash[moving][to];
                // update halfmove clock
                HalfmoveClock++;
                // move the rook
                if constexpr (WhiteMoving) { Pieces[WhiteRook] ^= 0xa0;               Squares[5]  = WhiteRook; Hash ^= PieceHash[WhiteRook][7]  ^ PieceHash[WhiteRook][5]; }
                else                       { Pieces[BlackRook] ^= 0xa000000000000000; Squares[61] = BlackRook; Hash ^= PieceHash[BlackRook][63] ^ PieceHash[BlackRook][61];}
                // update occupancy
                if constexpr (WhiteMoving) { WhiteOccupied ^= 0xf0;               AllOccupied ^= 0xf0; }
                else                       { BlackOccupied ^= 0xf000000000000000; AllOccupied ^= 0xf000000000000000; }
                break;
            case QueensideCastle:
                // move the king
                Pieces[moving] ^= fromTo;
                Squares[to]   = moving;
                // update hash
                Hash ^= PieceHash[moving][from] ^ PieceHash[moving][to];
                // update halfmove clock
                HalfmoveClock++;
                // move the rook
                if constexpr (WhiteMoving) { Pieces[WhiteRook] ^= 0x9;               Squares[3]  = WhiteRook; Hash ^= PieceHash[WhiteRook][0]  ^ PieceHash[WhiteRook][3];  }
                else                       { Pieces[BlackRook] ^= 0x900000000000000; Squares[59] = BlackRook; Hash ^= PieceHash[BlackRook][56] ^ PieceHash[BlackRook][59]; }
                // update occupancy
                if constexpr (WhiteMoving) { WhiteOccupied ^= 0x1d;               AllOccupied ^= 0x1d; }
                else                       { BlackOccupied ^= 0x1d00000000000000; AllOccupied ^= 0x1d00000000000000; }
                break;
            case Capture:
                // move the piece
                Pieces[moving] ^= fromTo;
                Squares[to]   = moving;
                // update halfmove clock
                HalfmoveClock = 0;
                LastIrreversiblePLY = ply;
                // remove captured piece
                Pieces[captured] ^= 1ULL << to;
                // update hash
                Hash ^= PieceHash[moving][from] ^ PieceHash[moving][to];
                Hash ^= PieceHash[captured][to];
                // update occupancy
                if constexpr (WhiteMoving) { WhiteOccupied ^= fromTo; BlackOccupied ^= 1ULL << to; } 
                else                       { BlackOccupied ^= fromTo; WhiteOccupied ^= 1ULL << to; }
                AllOccupied ^= 1ULL << from;
                break;
            case EnPassant:
                // move the piece
                Pieces[moving] ^= fromTo;
                Squares[to]   = moving;
                // update halfmove clock
                HalfmoveClock = 0;
                LastIrreversiblePLY = ply;
                // remove captured pawn
                Pieces[captured] ^= 1ULL << (WhiteMoving ? to - 8 : to + 8);
                // update hash
                Hash ^= PieceHash[moving][from] ^ PieceHash[moving][to];
                Hash ^= PieceHash[captured][WhiteMoving ? to - 8 : to + 8];
                // update occupancy
                if constexpr (WhiteMoving) { WhiteOccupied ^= fromTo; BlackOccupied ^= 1ULL << (to - 8); AllOccupied ^= fromTo | (1ULL << (to - 8)); } 
                else                       { BlackOccupied ^= fromTo; WhiteOccupied ^= 1ULL << (to + 8); AllOccupied ^= fromTo | (1ULL << (to + 8)); }
                break;
            default: // promotions
                // remove the pawn
                Pieces[moving] ^= 1ULL << from;
                // update halfmove clock
                HalfmoveClock = 0;
                LastIrreversiblePLY = ply;
                // place new piece
                int colorOffset = WhiteMoving ? 0 : 6;       // 0 = white pieces, 6 = black
                piece promo = colorOffset + 1 + PromotionPieceIndex(m);
                Pieces[promo] ^= 1ULL << to;
                Squares[to] = promo;
                // update hash
                Hash ^= PieceHash[moving][from];
                Hash ^= PieceHash[promo][to];
                // update occupancy
                if constexpr (WhiteMoving) { WhiteOccupied ^= fromTo; } 
                else                       { BlackOccupied ^= fromTo; }
                AllOccupied ^= fromTo;
                // handle captures
                if (IsCapture(m))
                {
                    // remove captured piece
                    Pieces[captured] ^= 1ULL << to;
                    // update hash
                    Hash ^= PieceHash[captured][to];
                    // update occupancy
                    if constexpr (WhiteMoving) { BlackOccupied ^= 1ULL << to; } 
                    else                       { WhiteOccupied ^= 1ULL << to; }
                    AllOccupied ^= 1ULL << to;
                }
                break;
        }

        // update fullmoves and flip the sides
        if constexpr (!WhiteMoving) FullmoveNumber++;
        WhiteToMove = !WhiteMoving;
        Hash ^= SideHash;
    }

    template<bool WhiteMoving>
    void UnmakeMove(move m)
    {
        int from = From(m);
        int to   = To(m);
        bitboard fromTo = (1ULL << from) | (1ULL << to);

        // update fullmoves and flip the sides
        WhiteToMove = WhiteMoving;
        if constexpr (!WhiteMoving) FullmoveNumber--;

        // restore irreversible state
        UndoInfo u = _undoStack[--ply];
        Castling            = u.Castling;
        EpSquare            = u.EpSquare;
        HalfmoveClock       = u.HalfmoveClock;
        Hash                = u.Hash;
        LastIrreversiblePLY = u.LastIrreversiblePLY;

        // move the piece back; promotions have to be handled separately
        piece nowOnTo = Squares[to];
        if (IsPromotion(m))
        {
            Pieces[nowOnTo] ^= 1ULL << to;
            Pieces[WhiteMoving ? WhitePawn : BlackPawn] ^= 1ULL << from;
            Squares[from] = WhiteMoving ? WhitePawn : BlackPawn;
        }
        else
        {
            Pieces[nowOnTo] ^= fromTo;
            Squares[from]   =  nowOnTo;
        }
        // update occupancy
        if constexpr (WhiteMoving) { WhiteOccupied ^= fromTo; }
        else                       { BlackOccupied ^= fromTo; }
        AllOccupied ^= fromTo;

        // Restore captured piece.
        if (IsCapture(m))
        {
            int capSq = IsEnPassant(m)
                ? (WhiteMoving ? to - 8 : to + 8)
                : to;
            Pieces[u.Captured] ^= 1ULL << capSq;
            Squares[capSq] = u.Captured;
            // update occupancy
            if constexpr (WhiteMoving) { BlackOccupied ^= 1ULL << capSq; }
            else                       { WhiteOccupied ^= 1ULL << capSq; }
            AllOccupied ^= 1ULL << capSq;
        }

        // Undo the castling rook move.
        if (Flag(m) == KingsideCastle)
        {
            if constexpr (WhiteMoving) { Pieces[WhiteRook] ^= 0xa0;               Squares[7]  = WhiteRook; }
            else                       { Pieces[BlackRook] ^= 0xa000000000000000; Squares[63] = BlackRook; }
            // update occupancy
            if constexpr (WhiteMoving) { WhiteOccupied ^= 0xa0;               AllOccupied ^= 0xa0; }
            else                       { BlackOccupied ^= 0xa000000000000000; AllOccupied ^= 0xa000000000000000; }
        }
        else if (Flag(m) == QueensideCastle)
        {
            if constexpr (WhiteMoving) { Pieces[WhiteRook] ^= 0x9;               Squares[0]  = WhiteRook; }
            else                       { Pieces[BlackRook] ^= 0x900000000000000; Squares[56] = BlackRook; }
            // update occupancy
            if constexpr (WhiteMoving) { WhiteOccupied ^= 0x9;               AllOccupied ^= 0x9; }
            else                       { BlackOccupied ^= 0x900000000000000; AllOccupied ^= 0x900000000000000; }
        }
    }
};