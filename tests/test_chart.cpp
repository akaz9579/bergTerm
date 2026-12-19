// Owner: Adib Rouf
// Tests for AsciiChart and PriceHistory::lastN. No FTXUI involved.
#include <cstddef>
#include <string>
#include <vector>

#include "TestRunner.h"
#include "core/PriceHistory.h"
#include "ui/AsciiChart.h"

using test::check;

namespace {

// The row index of the '*' in a column, or -1 if the column has none.
int rowOfPoint(const std::vector<std::string>& chart, std::size_t column) {
    for (std::size_t row = 0; row < chart.size(); ++row) {
        if (chart[row][column] == '*') {
            return static_cast<int>(row);
        }
    }
    return -1;
}

bool everyRowHasWidth(const std::vector<std::string>& chart, std::size_t width) {
    for (const std::string& row : chart) {
        if (row.size() != width) {
            return false;
        }
    }
    return true;
}

void testLastN() {
    PriceHistory history("TEST", {{"2026-01-01", 1.0}, {"2026-01-02", 2.0}, {"2026-01-03", 3.0}});
    std::vector<double> last2 = history.lastN(2);
    check(last2.size() == 2 && last2[0] == 2.0 && last2[1] == 3.0, "lastN(2) gives the two newest closes");
    check(history.lastN(10).size() == 3, "lastN larger than the history gives everything");
    check(history.lastN(0).empty(), "lastN(0) is empty");
}

void testEmptyInputs() {
    check(renderAsciiChart({}, 10, 5).empty(), "empty series gives an empty chart");
    check(renderAsciiChart({1.0, 2.0}, 0, 5).empty(), "zero width gives an empty chart");
    check(renderAsciiChart({1.0, 2.0}, 10, 0).empty(), "zero height gives an empty chart");
}

void testShape() {
    std::vector<std::string> chart = renderAsciiChart({1, 2, 3, 4, 5}, 5, 5);
    check(chart.size() == 5 && everyRowHasWidth(chart, 5), "chart is exactly height rows of width chars");

    // A steady rise: one point per row, lowest value bottom-left, highest top-right.
    check(rowOfPoint(chart, 0) == 4, "lowest value is on the bottom row");
    check(rowOfPoint(chart, 4) == 0, "highest value is on the top row");
    check(rowOfPoint(chart, 2) == 2, "middle value is on the middle row");

    std::vector<std::string> falling = renderAsciiChart({5, 4, 3, 2, 1}, 5, 5);
    check(rowOfPoint(falling, 0) == 0 && rowOfPoint(falling, 4) == 4, "a fall goes top-left to bottom-right");
}

void testFlatAndSingle() {
    std::vector<std::string> flat = renderAsciiChart({7, 7, 7, 7}, 4, 5);
    bool allMiddle = true;
    for (std::size_t c = 0; c < 4; ++c) {
        allMiddle = allMiddle && rowOfPoint(flat, c) == 2;
    }
    check(allMiddle, "a flat series is drawn on the middle row");

    std::vector<std::string> single = renderAsciiChart({42.0}, 6, 3);
    check(single.size() == 3 && everyRowHasWidth(single, 6), "one value still fills the requested size");
    check(rowOfPoint(single, 0) == 1 && rowOfPoint(single, 5) == 1, "one value is a flat line across");
}

void testResampling() {
    // More columns than values: every column still gets a point.
    std::vector<std::string> wide = renderAsciiChart({1, 2, 3}, 9, 3);
    bool everyColumn = true;
    for (std::size_t c = 0; c < 9; ++c) {
        everyColumn = everyColumn && rowOfPoint(wide, c) >= 0;
    }
    check(everyColumn, "a short series is stretched across the full width");

    // Fewer columns than values: the first and last values are kept.
    std::vector<double> many;
    for (int i = 0; i < 100; ++i) {
        many.push_back(i);
    }
    std::vector<std::string> narrow = renderAsciiChart(many, 10, 4);
    check(everyRowHasWidth(narrow, 10), "a long series fits the width");
    check(rowOfPoint(narrow, 0) == 3 && rowOfPoint(narrow, 9) == 0, "first and last values are kept");
}

void testConnected() {
    // A jump from the bottom to the top fills the rows in between with '|'.
    std::vector<std::string> chart = renderAsciiChart({0, 10}, 2, 5);
    check(chart[4][0] == '*' && chart[0][1] == '*', "jump endpoints are points");
    check(chart[1][1] == '|' && chart[2][1] == '|' && chart[3][1] == '|', "the jump is connected with |");
}

}  // namespace

void runChartTests() {
    testLastN();
    testEmptyInputs();
    testShape();
    testFlatAndSingle();
    testResampling();
    testConnected();
}
