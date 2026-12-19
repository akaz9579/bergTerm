// Owner: Adib Rouf
// One match from a security search ("search apple").
#pragma once

#include <string>

struct SearchResult {
    std::string symbol;
    std::string name;
    std::string exchange;  // for example NASDAQ; may be empty
};
