// Owner: Adib Rouf
// One row of data/quotes.csv. A plain value type that is copied freely.
#pragma once

#include <string>

struct Quote {
    std::string symbol;
    std::string name;
    double last = 0.0;
    double prevClose = 0.0;

    // Percent change from the previous close. Returns 0 when prevClose is 0.
    double changePct() const;
};
