#include "tournament_test.hpp"
#include <iostream>


int main() {

    engineConfig engine1Config = {{
        {"PhaseWeightPawn", 0.0},
        {"PhaseWeightKnight", 1.0},
        {"PhaseWeightBishop", 1.0},
        {"PhaseWeightRook", 2.0},
        {"PhaseWeightQueen", 4.0},
    }};

    engineConfig engine2Config = {{
        {"PhaseWeightPawn", 0.0},
        {"PhaseWeightKnight", 1.0},
        {"PhaseWeightBishop", 1.0},
        {"PhaseWeightRook", 2.0},
        {"PhaseWeightQueen", 4.0},
    }};

    std::optional<double> eloDiff = testELODiff({.engine1Config = engine1Config, .engine2Config = engine2Config, .rounds=100});

    if (eloDiff) std::cout << eloDiff.value() << "\n";
    else std::cout << "Error occured!\n";
    
    return 0;
}