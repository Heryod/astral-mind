#include "move.hpp"
#include "movegen.hpp"
#include "position.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>


template<bool WhiteToMove>
uint64_t Perft(Position& pos, int depth) {
    if (depth == 0) return 1ULL;

    move moves[256];
    move* end = Generate<WhiteToMove>(pos, moves);

    if (depth == 1) return end - moves;

    uint64_t nodes = 0;
    for (move* m = moves; m < end; ++m) {
        pos.MakeMove<WhiteToMove>(*m);
        nodes += Perft<!WhiteToMove>(pos, depth - 1);
        pos.UnmakeMove<WhiteToMove>(*m);
    }

    return nodes;
}


template<bool WhiteToMove>
inline void Divide(Position& pos, int depth) {
    move moves[256];
    move* end = Generate<WhiteToMove>(pos, moves);

    uint64_t nodes = 0;
    for (move* m = moves; m < end; ++m) {
        pos.MakeMove<WhiteToMove>(*m);
        uint64_t currentNodes = Perft<!WhiteToMove>(pos, depth - 1);
        pos.UnmakeMove<WhiteToMove>(*m);

        std::cout << ToUci(*m) << ": " << currentNodes << "\n";
        nodes += currentNodes;
    }

    std::cout << "\nNodes searched: " << nodes << "\n\n";
}