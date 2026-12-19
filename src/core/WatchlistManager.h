// Owner: Raby Meelar
// Named lists of symbols, kept in the order the user arranged them.
// Pinning a symbol moves it to the front of its list.
#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

class WatchlistManager {
public:
    // Throws invalid_argument for an empty or duplicate name.
    void createList(const std::string& name);
    // Throws out_of_range for an unknown list.
    void removeList(const std::string& name);
    bool hasList(const std::string& name) const;

    // All of these throw out_of_range for an unknown list.
    void addSymbol(const std::string& list, const std::string& symbol);     // invalid_argument if already there
    void removeSymbol(const std::string& list, const std::string& symbol);  // invalid_argument if not there
    void pinSymbol(const std::string& list, const std::string& symbol);     // moves it to the front
    // Moves the symbol to position index (clamped to the end). invalid_argument if not there.
    void moveSymbol(const std::string& list, const std::string& symbol, std::size_t index);

    std::vector<std::string> listNames() const;  // sorted by name
    const std::vector<std::string>& symbols(const std::string& list) const;

private:
    // Both versions throw out_of_range with a readable message for an unknown list.
    std::vector<std::string>& listFor(const std::string& name);
    const std::vector<std::string>& listFor(const std::string& name) const;

    std::map<std::string, std::vector<std::string>> lists_;
};
