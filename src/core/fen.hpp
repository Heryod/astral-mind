#pragma once

#include "board.hpp"
#include "position.hpp"

#include <sstream>


inline constexpr piece PieceFromChar(char c) {
    switch(c) {
        case 'P': return WhitePawn;
        case 'N': return WhiteKnight;
        case 'B': return WhiteBishop;
        case 'R': return WhiteRook;
        case 'Q': return WhiteQueen;
        case 'K': return WhiteKing;
        case 'p': return BlackPawn;
        case 'n': return BlackKnight;
        case 'b': return BlackBishop;
        case 'r': return BlackRook;
        case 'q': return BlackQueen;
        case 'k': return BlackKing;
    };
    return NoPiece;
}

inline int SquareFromName(std::string s) {
    return Square(s[1] - '1', s[0] - 'a');
}

inline void LoadFEN(Position& pos, std::string fen) {
    std::fill(pos.Pieces, pos.Pieces+12, 0ULL);

    pos.ply = 0;
    pos.LastIrreversiblePLY = 0;

    std::istringstream f(fen);

    // 1. Placement — rank 8 first
    std::string placement; f >> placement;

    int rank = 7, file = 0;
    for (char c: placement) {
        if (c == '/') { rank--; file=0; continue; }
        if (std::isdigit(c)) { file += c - '0'; continue; }
        int sq = Square(rank, file);
        piece p = PieceFromChar(c);
        pos.Squares[sq] = p;
        pos.Pieces[p] |= 1ULL << sq;
        file++;
    }

    // 2. Side to move
    std::string side; f >> side;
    pos.WhiteToMove = (side == "w");

    // 3. Castling
    pos.Castling = NoCastling;

    std::string castling; f >> castling;
    if (castling != "-")
        for (char c: castling)
            switch(c) {
                case 'K': pos.Castling |= WhiteKingside;  break;
                case 'Q': pos.Castling |= WhiteQueenside; break;
                case 'k': pos.Castling |= BlackKingside;  break;
                case 'q': pos.Castling |= BlackQueenside; break;
            };

    // 4. EP
    std::string ep; f >> ep;
    pos.EpSquare = (ep == "-") ? -1 : SquareFromName(ep);

    // 5 & 6 — optional in some FENs (for now ommiting those fields breaks UCI)
    std::string moves;
    pos.HalfmoveClock = (f >> moves) ? std::stoi(moves) : 0;
    pos.FullmoveNumber = (f >> moves) ? std::stoi(moves) : 1;

    // Aggregate occupancy
    pos.WhiteOccupied = 0ULL; pos.BlackOccupied = 0ULL;
    for (piece p = WhitePawn; p <= WhiteKing; p++)
        pos.WhiteOccupied |= pos.Pieces[p];
    for (piece p = BlackPawn; p <= BlackKing; p++)
        pos.BlackOccupied |= pos.Pieces[p];
    pos.AllOccupied = pos.WhiteOccupied | pos.BlackOccupied;

    // construct hash
    pos.Hash = pos.ZobristHash();
}

// inline constexpr char CharOf(piece p) { return "PNBRQKpnbrqk."[p]; };

// inline std::string SquareName(int sq) {
//     return std::string(1, 'a' + FileOf(sq)) + char('1' + RankOf(sq));
// }

// inline std::string CastlingString(uint8_t c)
// {
//     if (c == NoCastling) return "-";
//     std::ostringstream s;
//     if ((c & WhiteKingside)  != 0) s << 'K';
//     if ((c & WhiteQueenside) != 0) s << 'Q';
//     if ((c & BlackKingside)  != 0) s << 'k';
//     if ((c & BlackQueenside) != 0) s << 'q';
//     return s.str();
// }

// inline std::string CreateFEN(const Position& pos)
// {
//     std::ostringstream fen;

//     // 1. Placement
//     for (int rank = 7; rank >= 0; rank--)
//     {
//         int empties = 0;
//         for (int file = 0; file < 8; file++)
//         {
//             piece p = pos.Squares[Square(rank, file)];
//             if (p == NoPiece) { empties++; continue; }
//             if (empties > 0) { fen << empties; empties = 0; }
//             fen << CharOf(p);
//         }
//         if (empties > 0) fen << empties;
//         if (rank > 0) fen << '/';
//     }

//     // 2. Side to move
//     fen << ' ' << (pos.WhiteToMove ? 'w' : 'b');

//     // 3. Castling
//     fen << ' ' << CastlingString(pos.Castling);

//     // 4. EP
//     fen << ' ' << (pos.EpSquare < 0 ? "-" : SquareName(pos.EpSquare));

//     // 5 & 6
//     fen << ' ' << pos.HalfmoveClock << " " << pos.FullmoveNumber;

//     return fen.str();
// }


inline std::string Render(const Position& pos)
{
    std::ostringstream s;

    for (int rank = 7; rank >= 0; rank--)
    {
        s << rank + 1 << ' ';
        for (int file = 0; file < 8; file++)
        {
            int sq = Square(rank, file);
            piece p = ((1ULL << sq) & pos.AllOccupied) != 0 ? pos.Squares[sq] : NoPiece;
            s << "PNBRQKpnbrqk."[p] << ' ';
        }
        s << "\n";
    }
    s << "  a b c d e f g h\n";

    // s << "Side to move:   " << (pos.WhiteToMove ? "white" : "black") << "\n";
    // s << "Castling:       " << CastlingString(pos.Castling) << "\n";
    // s << "En passant:     " << (pos.EpSquare < 0 ? "-" : SquareName(pos.EpSquare)) << "\n";
    // s << "Halfmove clock: " << pos.HalfmoveClock << "\n";
    // s << "Fullmove:       " << pos.FullmoveNumber << "\n";

    return s.str();
}