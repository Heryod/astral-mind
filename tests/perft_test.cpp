#include "core/attacks.hpp"
#include "core/fen.hpp"
#include "core/legality.hpp"
#include "core/magic.hpp"
#include "core/perft.hpp"
#include "core/position.hpp"
#include "eval/evaluation.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

struct PerftCase {
    std::string name;
    std::string fen;
    int depth;
    uint64_t expected;
};

int main() {
    BuildCastlingMask();
    initHash();
    InitRookMasks();
    InitBishopMasks();
    InitRays();
    InitMagic();
    InitKnight();
    InitKing();
    InitPawn();
    BuildSquaresBetween();

    const std::vector<PerftCase> cases = {
        {"Startpos",   "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4, 197281ULL},
        {"Kiwipete",   "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862ULL},
        {"Position 3", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624ULL},
        {"Position 4", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4, 422333ULL},
        {"Position 5", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3, 62379ULL},
    };

    bool allPassed = true;
    for (const auto& tc : cases) {
        Position pos{};
        LoadFEN(pos, tc.fen);
        uint64_t got = pos.WhiteToMove ? Perft<true>(pos, tc.depth) : Perft<false>(pos, tc.depth);
        if (got != tc.expected) {
            std::cerr << "[FAIL] " << tc.name << " d" << tc.depth
                      << ": expected " << tc.expected << ", got " << got << "\n";
            allPassed = false;
        } else {
            std::cout << "[PASS] " << tc.name << " d" << tc.depth << " = " << got << "\n";
        }
    }

    Position whiteQueen{};
    LoadFEN(whiteQueen, "4k3/8/8/8/8/8/8/3QK3 w - - 0 1");
    Position blackQueen{};
    LoadFEN(blackQueen, "4k3/3q4/8/8/8/8/8/4K3 w - - 0 1");

    if (eval(whiteQueen) != 90 || eval(blackQueen) != -90) {
        std::cerr << "[FAIL] Material evaluation does not account for both colors\n";
        allPassed = false;
    } else {
        std::cout << "[PASS] Material evaluation counts both colors\n";
    }

    return allPassed ? EXIT_SUCCESS : EXIT_FAILURE;
}
