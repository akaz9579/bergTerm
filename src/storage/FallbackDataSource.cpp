// Owner: Adib Rouf
#include "storage/FallbackDataSource.h"

#include <exception>
#include <utility>

FallbackDataSource::FallbackDataSource(std::unique_ptr<IDataSource> primary,
                                       std::unique_ptr<IDataSource> backup)
    // Move: unique_ptr cannot be copied, so ownership passes from the parameters to the members.
    : primary_(std::move(primary)), backup_(std::move(backup)) {}

IDataSource* FallbackDataSource::active() const {
    return usingBackup_ ? backup_.get() : primary_.get();
}

std::vector<Quote> FallbackDataSource::loadQuotes() {
    if (!usingBackup_) {
        try {
            return primary_->loadQuotes();
        } catch (const std::exception& e) {
            usingBackup_ = true;
            reason_ = e.what();
        }
    }
    return backup_->loadQuotes();
}

PriceHistory FallbackDataSource::loadHistory(const std::string& symbol) {
    return active()->loadHistory(symbol);
}

std::vector<Quote> FallbackDataSource::fetchQuotes(const std::vector<std::string>& symbols) {
    return active()->fetchQuotes(symbols);
}

std::vector<SearchResult> FallbackDataSource::search(const std::string& query) {
    return active()->search(query);
}

std::string FallbackDataSource::label() const {
    if (!usingBackup_) {
        return primary_->label();
    }
    // Keep it short: the status bar shares the line with the current message.
    std::string reason = reason_.size() > 60 ? reason_.substr(0, 57) + "..." : reason_;
    return backup_->label() + " (" + reason + ")";
}
