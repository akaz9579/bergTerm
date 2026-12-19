// Owner: shared (all three)
#include <iostream>

#include "TestRunner.h"

void runCsvTests();        // test_csv.cpp (Adib)
void runPortfolioTests();  // test_portfolio.cpp (Raby)
void runChartTests();      // test_chart.cpp (Adib)
void runLiveTests();       // test_live.cpp (Adib)

int main() {
    runCsvTests();
    runPortfolioTests();
    runChartTests();
    runLiveTests();

    if (test::failures() == 0) {
        std::cout << "All tests passed\n";
        return 0;
    }
    std::cout << test::failures() << " test(s) failed\n";
    return 1;
}
