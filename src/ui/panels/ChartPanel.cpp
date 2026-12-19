// Owner: Aman Kazi
#include "ui/panels/ChartPanel.h"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

#include "core/MarketDataService.h"
#include "ui/AsciiChart.h"
#include "ui/Format.h"
#include "ui/Theme.h"

using namespace ftxui;

namespace {
const int kMinChartWidth = 10;
const int kMinChartRows = 3;
}  // namespace

ChartPanel::ChartPanel(MarketDataService& market) : market_(market) {}

void ChartPanel::setSymbol(const std::string& symbol) {
    symbol_ = symbol;
}

void ChartPanel::setArea(int width, int height) {
    width_ = width;
    height_ = height;
}

std::string ChartPanel::title() const {
    if (symbol_.empty()) {
        return "Chart";
    }
    if (daysShown_ == 0) {
        return "Chart " + symbol_;
    }
    return "Chart " + symbol_ + ", last " + std::to_string(daysShown_) + " days";
}

Element ChartPanel::render(bool /*focused*/) {
    daysShown_ = 0;
    if (symbol_.empty()) {
        return text("No symbol selected") | color(theme::muted);
    }
    auto failure = failures_.find(symbol_);
    if (failure != failures_.end()) {
        return paragraph(failure->second) | color(theme::down);
    }

    // Raw pointer: non-owning, points into the market service's history cache, which outlives this frame.
    const PriceHistory* history = nullptr;
    try {
        history = &market_.history(symbol_);
    } catch (const std::out_of_range&) {
        return text("No history for " + symbol_) | color(theme::muted);
    } catch (const std::exception& e) {
        // A malformed history file or a failed live fetch shows its error here instead of
        // crashing the app (an exception escaping render() would end the program).
        // Remembered so the file is not re-read every frame; clearFailures() forgets it.
        failures_[symbol_] = e.what();
        return paragraph(e.what()) | color(theme::down);
    }
    if (history->points().empty()) {
        return text("No history for " + symbol_) | color(theme::muted);
    }

    // The price labels sit left of the chart. No close is above the all-time high, and positive
    // prices never print wider than a larger one, so its width fits every label.
    double allTimeHigh = 0.0;
    for (const PricePoint& p : history->points()) {
        allTimeHigh = std::max(allTimeHigh, p.close);
    }
    const int labelWidth = static_cast<int>(format::price(allTimeHigh).size()) + 1;
    const int chartWidth = width_ - labelWidth;
    const int chartRows = height_ - 1;  // the last row holds the dates
    if (chartWidth < kMinChartWidth || chartRows < kMinChartRows) {
        return text("Make the terminal larger to see the chart") | color(theme::muted);
    }

    // One day per column, or the whole history (stretched) if it is shorter than the chart.
    std::vector<double> closes = history->lastN(static_cast<std::size_t>(chartWidth));
    daysShown_ = closes.size();

    std::vector<std::string> lines = renderAsciiChart(closes, static_cast<std::size_t>(chartWidth),
                                                      static_cast<std::size_t>(chartRows));
    const Color lineColor = closes.back() < closes.front() ? theme::down : theme::up;

    Elements rows;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::string label;
        if (i == 0) {
            label = format::price(*std::max_element(closes.begin(), closes.end()));
        } else if (i + 1 == lines.size()) {
            label = format::price(*std::min_element(closes.begin(), closes.end()));
        }
        rows.push_back(hbox({
            text(label) | color(theme::muted) | size(WIDTH, EQUAL, labelWidth),
            text(lines[i]) | color(lineColor),
        }));
    }

    // Reference into the cached history, which stays valid for this frame.
    const std::vector<PricePoint>& points = history->points();
    std::string firstDate = points[points.size() - closes.size()].date;
    std::string lastDate = points.back().date;
    // Two full dates need 20 columns plus a 1-column gap; on a narrower chart drop the
    // year ("2026-11-23" -> "11-23") so they never run into each other.
    if (chartWidth < 21 && firstDate.size() > 5 && lastDate.size() > 5) {
        firstDate = firstDate.substr(5);
        lastDate = lastDate.substr(5);
    }
    rows.push_back(hbox({
        text("") | size(WIDTH, EQUAL, labelWidth),
        text(firstDate) | color(theme::muted),
        filler(),
        text(lastDate) | color(theme::muted),
    }));
    return vbox(std::move(rows));
}

bool ChartPanel::handleEvent(const Event& /*event*/) {
    return false;
}

void ChartPanel::clearFailures() {
    failures_.clear();
}
