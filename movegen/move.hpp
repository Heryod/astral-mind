#pragma once

#include "board.hpp"

#include <string>


using move = uint16_t;


enum MoveFlag : int {
    Quiet                = 0,
    DoublePawnPush       = 1,
    KingsideCastle       = 2,
    QueensideCastle      = 3,
    Capture              = 4,
    EnPassant            = 5,
    PromoteKnight        = 8,
    PromoteBishop        = 9,
    PromoteRook          = 10,
    PromoteQueen         = 11,
    PromoCaptureKnight   = 12,
    PromoCaptureBishop   = 13,
    PromoCaptureRook     = 14,
    PromoCaptureQueen    = 15,
};


static inline constexpr move Move(const int from, const int to, const int flag) {
    return (flag << 12) | (from << 6) | to;
}

static inline constexpr int To(const move m)   { return  m        & 0x3F; }
static inline constexpr int From(const move m) { return (m >>  6) & 0x3F; }
static inline constexpr int Flag(const move m) { return (m >> 12) & 0x3F; }

static inline constexpr bool IsCapture(const move m)   { return (Flag(m) & 0b0100) != 0; }
static inline constexpr bool IsPromotion(const move m) { return (Flag(m) & 0b1000) != 0; }
static inline constexpr bool IsEnPassant(const move m) { return  Flag(m) == EnPassant; }
static inline constexpr bool IsCastle(const move m)    { return  Flag(m) == KingsideCastle
                                                       || Flag(m) == QueensideCastle; }

// 0=Knight, 1=Bishop, 2=Rook, 3=Queen. Only valid when IsPromotion.
static inline constexpr int PromotionPieceIndex(const move m) { return Flag(m) & 0b0011; }


static inline void AppendSquare(std::string& s, const int sq) {
    s += char('a' + FileOf(sq));
    s += char('1' + RankOf(sq));
}

static inline std::string ToUci(const move m) {
    std::string s = "";
    AppendSquare(s, From(m)); AppendSquare(s, To(m));
    if (IsPromotion(m)) s += "nbrq"[PromotionPieceIndex(m)];
    return s;
}