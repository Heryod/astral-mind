#include "core/attacks.hpp"
#include "core/fen.hpp"
#include "core/legality.hpp"
#include "core/magic.hpp"
#include "core/move.hpp"
#include "core/perft.hpp"
#include "core/movegen.hpp"
#include "core/position.hpp"
#include "search/search.hpp"

#include <iostream>
#include <sstream>
#include <string>


int UCItoPromoFlag(char c) {
    switch (c) {
        case ('n'): return 0b1000;
        case ('b'): return 0b1001;
        case ('r'): return 0b1010;
        case ('q'): return 0b1011;
    }
    return 0;
}


void makeUCImove(Position& pos, std::string m) {
    int from        = SquareFromName(m.substr(0, 2));
    int to          = SquareFromName(m.substr(2, 2));
    int partialFlag = (m.length() == 5) ? UCItoPromoFlag(m[4]) : 0;

    move partialMove  = Move(from, to, partialFlag);
    int  matchingMask = (m.length() == 5) ? 0b1011111111111111 : 0b111111111111;

    move moves[256];
    move* end = pos.WhiteToMove ? Generate<true>(pos, moves) : Generate<false>(pos, moves);

    for (move* generated = moves; generated < end; ++generated) {
        if ((*generated & matchingMask) == partialMove) {
            pos.WhiteToMove ? pos.MakeMove<true>(*generated) : pos.MakeMove<false>(*generated);
            return;
        }
    }
}


int main() {
    std::cout.setf(std::ios::unitbuf);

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

    std::string input;
    std::stringstream ss;

    Position pos;

    while (std::getline(std::cin, input))
    {
        if (input == "uci")
        {
            std::cout << "id name Astral-Mind\n";
            std::cout << "id author AI10101\n";
            std::cout << "uciok\n";
        }
        else if (input == "isready")
        {
            std::cout << "readyok\n";
        }
        else if (input == "ucinewgame")
        {
            pos = Position();
        }
        else if (input.rfind("position", 0) == 0)
        {
            ss.clear();
            ss.str(input);

            std::string temp;

            ss >> temp; // position
            ss >> temp; // "fen" or "startpos"

            if (temp == "fen") {
                std::string fen = "";
                for (int i=0; i<6; i++) { // read 6 fen parts
                    ss >> temp;
                    fen += temp;
                    if (i < 5) fen += ' ';
                }
                LoadFEN(pos, fen);
            }
            else {
                LoadFEN(pos, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
            }

            if (ss >> temp && temp == "moves")
                while (ss >> temp)
                    makeUCImove(pos, temp);
        }
        else if (input.rfind("go", 0) == 0)
        {
            // move bestMove = pos.WhiteToMove ? Search<true>(pos, 5, -INF, INF,  true) : Search<false>(pos, 5, -INF, INF,  true);  
            int depth = 3;
            move bestMove = pos.WhiteToMove ? Searcher<true>(pos, depth, true, -INF, INF) : Searcher<false>(pos, depth, true, -INF, INF);
            std::cout << "bestmove " << ToUci(bestMove) << "\n";
            // std::cout << "ended search" << '\n';
        }
        else if (input == "d")
        {
            std::cout << Render(pos);
        }
        else if (input.rfind("perft", 0) == 0)
        {
            int depth = std::stoi(input.substr(6));
            pos.WhiteToMove ? Divide<true>(pos, depth) : Divide<false>(pos, depth);
        }
        else if (input == "quit")
        {
            return 0;
        }
    }

    return 0;
}
