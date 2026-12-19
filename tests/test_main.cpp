// Owner: shared (all three)
#include <iostream>

#include "TestRunner.h"

void runCsvTests();        // test_csv.cpp (Adib)
void runPortfolioTests();  // test_portfolio.cpp (Raby)
void runChartTests();      // test_chart.cpp (Adib)
void runLiveTests();       // test_live.cpp (Adib)
void runResearchTests();   // test_research.cpp (Adib)

void runResearch6Tests();  // test_research6.cpp (phase 6)

void runResearch7Tests();  // test_research7.cpp (phase 7)


int main() {
    runCsvTests();
    runPortfolioTests();
    runChartTests();
    runLiveTests();
    runResearchTests();

    runResearch6Tests();

    runResearch7Tests();

    if (test::failures() == 0) {
        std::cout << "All tests passed\n";
        return 0;
    }
    std::cout << test::failures() << " test(s) failed\n";
    return 1;
}
