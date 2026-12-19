// Owner: Adib Rouf
// Design pattern: Decorator. Wraps two data sources behind the same IDataSource
// interface: the live one, and the sample files as a backup. If the live source
// cannot load at startup (no internet, no Python, Yahoo blocking us), the app
// switches to the backup for the rest of the session and says so in the status
// bar, so a demo never depends on the network.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "core/IDataSource.h"

class FallbackDataSource : public IDataSource {
public:
    // unique_ptr by value: this object becomes the only owner of both sources.
    FallbackDataSource(std::unique_ptr<IDataSource> primary, std::unique_ptr<IDataSource> backup);

    // Tries the primary; on failure remembers why and uses the backup from then on.
    std::vector<Quote> loadQuotes() override;
    // The rest go to whichever source is active. Later live failures (one refresh
    // timing out) are reported as errors, not a switch, so live and sample
    // prices are never mixed in one session.
    PriceHistory loadHistory(const std::string& symbol) override;
    std::vector<Quote> fetchQuotes(const std::vector<std::string>& symbols) override;
    std::vector<SearchResult> search(const std::string& query) override;
    std::string label() const override;

private:
    // Raw pointer: non-owning, points at primary_ or backup_, which this object owns.
    IDataSource* active() const;

    std::unique_ptr<IDataSource> primary_;
    std::unique_ptr<IDataSource> backup_;
    bool usingBackup_ = false;
    std::string reason_;  // why the primary failed, for the status bar
};
