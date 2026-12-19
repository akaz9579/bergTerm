// Owner: Adib Rouf
#include "ui/AsciiChart.h"

#include <algorithm>
#include <cmath>

std::vector<std::string> renderAsciiChart(const std::vector<double>& values, std::size_t width,
                                          std::size_t height) {
    if (values.empty() || width == 0 || height == 0) {
        return {};
    }

    // 1. Pick one value per column. The first column gets the first value and the
    //    last column the last value; columns in between are spread evenly, which
    //    stretches a short series and samples a long one.
    const std::size_t n = values.size();
    std::vector<double> columns(width);
    for (std::size_t c = 0; c < width; ++c) {
        std::size_t index = width == 1 ? n - 1 : c * (n - 1) / (width - 1);
        columns[c] = values[index];
    }

    // 2. Map each value to a row: the highest value is row 0 (the top line).
    const double low = *std::min_element(columns.begin(), columns.end());
    const double high = *std::max_element(columns.begin(), columns.end());
    // Lambda: value -> row. Captures low, high and height by value; they never change.
    auto rowFor = [low, high, height](double value) -> std::size_t {
        if (high == low) {
            return height / 2;  // a flat series sits in the middle
        }
        double fromTop = (high - value) / (high - low) * static_cast<double>(height - 1);
        return static_cast<std::size_t>(std::lround(fromTop));
    };

    // 3. Draw. '*' marks each point; '|' fills the rows between neighbouring
    //    points so the line reads as continuous.
    std::vector<std::string> grid(height, std::string(width, ' '));
    std::size_t previousRow = rowFor(columns[0]);
    for (std::size_t c = 0; c < width; ++c) {
        std::size_t row = rowFor(columns[c]);
        if (c > 0) {
            std::size_t top = std::min(row, previousRow);
            std::size_t bottom = std::max(row, previousRow);
            for (std::size_t r = top + 1; r < bottom; ++r) {
                grid[r][c] = '|';
            }
        }
        grid[row][c] = '*';
        previousRow = row;
    }
    return grid;
}
