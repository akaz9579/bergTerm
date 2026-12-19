// Owner: Raby Meelar
// How many shares of one symbol the simulated portfolio holds, and their average cost.
#pragma once

#include <string>

struct Position {
    std::string symbol;
    int quantity = 0;
    double avgCost = 0.0;  // average price paid per share
};
