// Owner: Adib Rouf
// Daily closing prices for one symbol, oldest first (data/history/<SYMBOL>.csv).
#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct PricePoint {
    std::string date;
    double close = 0.0;
};

class PriceHistory {
public:
    // Takes the vector by value and moves it in, so callers can hand over a temporary cheaply.
    PriceHistory(std::string symbol, std::vector<PricePoint> points);

    const std::string& symbol() const;
    const std::vector<PricePoint>& points() const;

    // The last n closing prices, oldest first. Returns all of them if there are fewer than n.
    std::vector<double> lastN(std::size_t n) const;

private:
    std::string symbol_;
    std::vector<PricePoint> points_;
};
