// Owner: Adib Rouf
#include "core/PriceHistory.h"

#include <utility>

PriceHistory::PriceHistory(std::string symbol, std::vector<PricePoint> points)
    // By value then moved: the object keeps its own copy of the symbol and points, with no extra copy.
    : symbol_(std::move(symbol)), points_(std::move(points)) {}

const std::string& PriceHistory::symbol() const {
    return symbol_;
}

const std::vector<PricePoint>& PriceHistory::points() const {
    return points_;
}

std::vector<double> PriceHistory::lastN(std::size_t n) const {
    std::size_t start = points_.size() > n ? points_.size() - n : 0;
    std::vector<double> closes;
    for (std::size_t i = start; i < points_.size(); ++i) {
        closes.push_back(points_[i].close);
    }
    return closes;
}
