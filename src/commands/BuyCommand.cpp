// Owner: Aman Kazi
#include "commands/BuyCommand.h"

#include <stdexcept>
#include <utility>

#include "core/MarketDataService.h"
#include "core/PortfolioManager.h"

BuyCommand::BuyCommand(PortfolioManager& portfolio, const MarketDataService& market,
                       std::string symbol, int quantity)
    // By value then moved: the object keeps its own copy of the string, with no extra copy.
    : portfolio_(portfolio), market_(market), symbol_(std::move(symbol)), quantity_(quantity) {}

void BuyCommand::execute() {
    if (quantity_ <= 0) {
        throw std::invalid_argument("quantity must be a positive whole number");
    }
    // Raw pointer: non-owning, points into the market service's quote list.
    const Quote* quote = market_.find(symbol_);
    if (quote == nullptr) {
        throw std::invalid_argument("unknown symbol " + symbol_);
    }
    portfolio_.buy(symbol_, quantity_, quote->last);
    done_ = Transaction{Side::Buy, symbol_, quantity_, quote->last};
}

void BuyCommand::undo() {
    portfolio_.revert(done_);
}

std::string BuyCommand::name() const {
    return "buy " + symbol_ + " " + std::to_string(quantity_);
}
