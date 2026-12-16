#pragma once

#include "core/move.hpp"
#include "core/position.hpp"

#include <cstddef>
#include <cstdint>

constexpr uint16_t hashfEXACT = 0;
constexpr uint16_t hashfALPHA = 1;
constexpr uint16_t hashfBETA = 2;

constexpr int16_t VAL_UNKNOWN = 32767; // int16_t MAX

struct TT {
    bitboard key = 0;
    uint16_t depth = 0;
    uint16_t flag = hashfEXACT;
    int16_t  value = 0;
    move     bestMove = 0;

    TT() = default;
    constexpr TT(bitboard k, uint16_t d, uint16_t f, int16_t v, move m) noexcept
        : key(k), depth(d), flag(f), value(v), bestMove(m) {
    }

    constexpr bool CanCutoff(uint16_t reqDepth, int16_t alpha, int16_t beta, int16_t& outVal) const noexcept {
        if (depth < reqDepth) {
            return false;
        }
        if (flag == hashfEXACT) {
            outVal = value;
            return true;
        }
        if (flag == hashfALPHA && value <= alpha) {
            // outVal = alpha;
            outVal = value;
            return true;
        }
        if (flag == hashfBETA && value >= beta) {
            // outVal = beta;
            outVal = value;
            return true;
        }
        return false;
    }
};

struct Transpositions {
    static constexpr int SIZE = 16;
    static constexpr size_t COUNT = size_t{ 1 } << SIZE;
    static constexpr size_t MASK = COUNT - 1;

    TT Entries[COUNT];

    constexpr size_t getEntryIndex(bitboard hash) const noexcept {
        return static_cast<size_t>(hash) & MASK;
    }

    constexpr void clear() noexcept {
        for (size_t i = 0; i < COUNT; ++i) {
            Entries[i] = TT{};
        }
    }

    void record(const Position& pos, uint16_t depth, uint16_t flag, int16_t score, move bestMove = 0) noexcept {
        size_t idx = getEntryIndex(pos.Hash);
        TT& slot = Entries[idx];

        if ((slot.key != pos.Hash) || (slot.depth <= depth) || (flag == hashfEXACT && slot.flag != hashfEXACT)) {
            bool samePos = (slot.key == pos.Hash);
            slot.key = pos.Hash;
            slot.depth = depth;
            slot.flag = flag;
            slot.value = score;
            if (!samePos) {
                slot.bestMove = 0;
            }
            if (bestMove != 0) {
                slot.bestMove = bestMove;
            }
        }
    }

    int16_t probe(bitboard hash, uint16_t reqDepth, int16_t alpha, int16_t beta, move* outBestMove = nullptr) const noexcept {
        const TT& slot = Entries[getEntryIndex(hash)];

        if (slot.key != hash) {
            return VAL_UNKNOWN;
        }

        if (outBestMove != nullptr) {
            *outBestMove = slot.bestMove;
        }

        int16_t outVal = VAL_UNKNOWN;
        if (slot.CanCutoff(reqDepth, alpha, beta, outVal)) {
            return outVal;
        }
        return VAL_UNKNOWN;
    }
};

inline Transpositions transpositions;