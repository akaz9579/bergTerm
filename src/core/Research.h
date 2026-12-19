// Owner: Adib Rouf
// The extra data behind the function screens (DES, HP, CN, FA, ANR, MKT).
// std::optional marks numbers Yahoo may not have for every security (an ETF
// has no P/E ratio, a new company no dividend), so "missing" is never confused
// with 0.
#pragma once

#include <optional>
#include <string>

// ---- Phase 6: DES, HP, CN -----------------------------------------------

// DES: what the company is and the headline numbers.
struct CompanyProfile {
    std::string symbol;
    std::string name;
    std::string sector;
    std::string industry;
    std::string country;
    std::string website;
    std::string summary;  // the business description, one long paragraph
    std::optional<double> marketCap;
    std::optional<double> peRatio;        // trailing price / earnings
    std::optional<double> forwardPe;
    std::optional<double> dividendYield;  // percent, for example 0.45 means 0.45%
    std::optional<double> beta;
    std::optional<double> week52High;
    std::optional<double> week52Low;
    std::optional<long long> employees;
};

// HP: one trading day.
struct PriceBar {
    std::string date;  // YYYY-MM-DD
    double open = 0.0;
    double high = 0.0;
    double low = 0.0;
    double close = 0.0;
    long long volume = 0;
};

// CN: one headline.
struct NewsItem {
    std::string date;  // YYYY-MM-DD
    std::string title;
    std::string publisher;
    std::string link;
};

// ---- Phase 7: FA, ANR, MKT -----------------------------------------------

// FA: one fiscal year of the income statement.
struct FinancialYear {
    std::string year;  // for example "2025"
    std::optional<double> revenue;
    std::optional<double> netIncome;
    std::optional<double> eps;  // diluted earnings per share
};

// ANR: what analysts recommend and where they think the price is going.
struct AnalystSummary {
    std::string symbol;
    int strongBuy = 0;
    int buy = 0;
    int hold = 0;
    int sell = 0;
    int strongSell = 0;
    std::string recommendation;  // for example "buy"; may be empty
    std::optional<double> targetMean;
    std::optional<double> targetHigh;
    std::optional<double> targetLow;
    std::optional<double> current;
};
