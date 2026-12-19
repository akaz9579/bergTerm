// Owner: Aman Kazi
#include "ui/TerminalApp.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <stdexcept>
#include <utility>
#include <vector>

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/screen/terminal.hpp>

#include "commands/AddToWatchlistCommand.h"
#include "commands/BuyCommand.h"
#include "commands/OpenFunctionCommand.h"
#include "commands/OpenSymbolCommand.h"
#include "commands/PinSymbolCommand.h"
#include "commands/RemoveFromWatchlistCommand.h"
#include "commands/SellCommand.h"
#include "ui/Theme.h"

using namespace ftxui;

namespace {

const int kMinWidth = 70;
const int kMinHeight = 20;

std::string toUpper(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return text;
}

std::string toLower(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

// Parses a share count. Throws invalid_argument unless it is a positive whole number.
int parseQuantity(const std::string& word) {
    std::size_t used = 0;
    int qty = 0;
    try {
        qty = std::stoi(word, &used);
    } catch (const std::exception&) {
        throw std::invalid_argument("quantity must be a positive whole number");
    }
    if (used != word.size() || qty <= 0) {
        throw std::invalid_argument("quantity must be a positive whole number");
    }
    return qty;
}

// List names end up as a CSV field, so allow only letters, digits, - and _.
void requireListName(const std::string& name) {
    for (char c : name) {
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') {
            throw std::invalid_argument("list names may use only letters, digits, - and _");
        }
    }
}

void requireArgs(const std::vector<std::string>& args, std::size_t count) {
    if (args.size() != count) {
        throw std::invalid_argument("expected " + std::to_string(count) + " word(s) after the command");
    }
}

}  // namespace

TerminalApp::TerminalApp(std::unique_ptr<IDataSource> source, std::unique_ptr<IResearchSource> research,
                         std::string userDir, double startingCash)
    // Move: the app takes sole ownership of both sources; the caller's pointers are now empty.
    : market_(std::move(source)),
      research_(std::move(research)),
      portfolio_(startingCash),
      // Copy, not move: the constructor body still needs userDir below.
      storage_(userDir),
      workspace_(market_, research_, watchlists_, portfolio_) {
    // userDir is "<project>/user", so its parent folder is the project folder.
    std::string parent = std::filesystem::path(userDir).parent_path().string();
    projectRoot_ = parent.empty() ? "" : parent + "/";  // empty means: leave paths as they are
    registerCommands();
}

void TerminalApp::registerCommands() {
    // Every factory captures this: the registry is a member, so it never outlives the app.
    // A factory only builds the command; CommandRegistry runs it and keeps it for undo.

    // Lambda shared by quote and chart: both just select the symbol.
    auto openSymbol = [this](const std::vector<std::string>& args) -> std::unique_ptr<ICommand> {
        requireArgs(args, 1);
        std::string symbol = toUpper(args[0]);
        requireQuote(symbol);
        return std::make_unique<OpenSymbolCommand>(workspace_, symbol);
    };
    // Copied into each registration (it only captures this), so quote and chart share one lambda.
    registry_.add("quote", "quote SYM", openSymbol);
    registry_.add("chart", "chart SYM", openSymbol);
    registry_.add("gp", "gp SYM", openSymbol);  // GP, the terminal's price graph, is the chart

    // Function screens. One factory per code, made by this lambda; each captures
    // this plus its own code by value, so it keeps its copy after this function returns.
    auto openFunction = [this](const std::string& code, bool needsSymbol) {
        return [this, code, needsSymbol](const std::vector<std::string>& args) -> std::unique_ptr<ICommand> {
            if (!needsSymbol) {
                requireArgs(args, 0);
                return std::make_unique<OpenFunctionCommand>(workspace_, code, "");
            }
            requireArgs(args, 1);
            std::string symbol = toUpper(args[0]);
            requireQuote(symbol);  // checks the symbol and loads its quote
            return std::make_unique<OpenFunctionCommand>(workspace_, code, symbol);
        };
    };
    // Phase 6
    registry_.add("des", "des SYM", openFunction("DES", true));
    registry_.add("hp", "hp SYM", openFunction("HP", true));
    registry_.add("cn", "cn SYM", openFunction("CN", true));

    // Phase 7
    registry_.add("fa", "fa SYM", openFunction("FA", true));
    registry_.add("anr", "anr SYM", openFunction("ANR", true));
    registry_.add("mkt", "mkt", openFunction("MKT", false));

    registry_.add("buy", "buy SYM QTY", [this](const std::vector<std::string>& args) {
        requireArgs(args, 2);
        int quantity = parseQuantity(args[1]);  // check the words before any network fetch
        requireQuote(toUpper(args[0]));
        // make_unique returns unique_ptr<BuyCommand>; it converts to unique_ptr<ICommand>.
        return std::unique_ptr<ICommand>(
            std::make_unique<BuyCommand>(portfolio_, market_, toUpper(args[0]), quantity));
    });
    registry_.add("sell", "sell SYM QTY", [this](const std::vector<std::string>& args) {
        requireArgs(args, 2);
        int quantity = parseQuantity(args[1]);
        requireQuote(toUpper(args[0]));
        return std::unique_ptr<ICommand>(
            std::make_unique<SellCommand>(portfolio_, market_, toUpper(args[0]), quantity));
    });

    registry_.add("watch", "watch add|remove|pin LIST SYM",
                  [this](const std::vector<std::string>& args) -> std::unique_ptr<ICommand> {
                      requireArgs(args, 3);
                      const std::string action = toLower(args[0]);
                      // Reference into args, which outlives this lambda body; no copy needed.
                      const std::string& list = args[1];
                      const std::string symbol = toUpper(args[2]);
                      requireListName(list);
                      if (action == "add") {
                          requireQuote(symbol);
                          return std::make_unique<AddToWatchlistCommand>(watchlists_, list, symbol);
                      }
                      if (action == "remove") {
                          return std::make_unique<RemoveFromWatchlistCommand>(watchlists_, list, symbol);
                      }
                      if (action == "pin") {
                          return std::make_unique<PinSymbolCommand>(watchlists_, list, symbol);
                      }
                      throw std::invalid_argument("watch needs add, remove or pin");
                  });
}

void TerminalApp::setStatus(const std::string& message, bool isError) {
    status_ = message;
    // "/Users/.../bergTerm/data/quotes.csv:1: ..." becomes "data/quotes.csv:1: ...".
    std::size_t at = 0;
    while (!projectRoot_.empty() && (at = status_.find(projectRoot_, at)) != std::string::npos) {
        status_.erase(at, projectRoot_.size());
    }
    statusIsError_ = isError;
}

void TerminalApp::requireQuote(const std::string& symbol) {
    // ensure() may run a live fetch; a fetch failure throws runtime_error, shown without the usage line.
    if (market_.ensure(symbol) == nullptr) {
        throw std::invalid_argument("unknown symbol " + symbol);
    }
}

void TerminalApp::search(const std::string& query) {
    if (query.empty()) {
        setStatus("Usage: search NAME OR SYMBOL", true);
        return;
    }
    try {
        std::vector<SearchResult> results = market_.lookup(query);
        std::size_t count = results.size();
        workspace_.showSearchResults(query, std::move(results));
        workspace_.selectFromWatchlist();
        setStatus(std::to_string(count) + " result(s) for '" + query +
                  "'. j and k to move, Enter to open, h or l to go back.");
    } catch (const std::exception& e) {
        setStatus(e.what(), true);
    }
}

void TerminalApp::refresh() {
    try {
        std::size_t count = market_.refreshAll();
        workspace_.marketChanged();  // the portfolio's total value depends on the prices
        research_.clear();           // function screens fetch fresh data too
        workspace_.reloadFunction();
        setStatus("Refreshed " + std::to_string(count) + " quote(s)");
    } catch (const std::exception& e) {
        setStatus(e.what(), true);
    }
}

void TerminalApp::loadSavedSymbols() {
    std::vector<std::string> missing;
    auto addIfMissing = [this, &missing](const std::string& symbol) {
        if (market_.find(symbol) == nullptr &&
            std::find(missing.begin(), missing.end(), symbol) == missing.end()) {
            missing.push_back(symbol);
        }
    };
    for (const std::string& list : watchlists_.listNames()) {
        for (const std::string& symbol : watchlists_.symbols(list)) {
            addIfMissing(symbol);
        }
    }
    for (const Position& p : portfolio_.positions()) {
        addIfMissing(p.symbol);
    }
    if (missing.empty()) {
        return;
    }
    // A failure here is only a warning: the saved data itself loaded fine.
    try {
        market_.refresh(missing);
        workspace_.marketChanged();
    } catch (const std::exception& e) {
        setStatus(std::string("Some saved symbols have no quote: ") + e.what(), true);
    }
}

void TerminalApp::loadData() {
    // A malformed file throws runtime_error with its name and line; show it instead of crashing.
    try {
        market_.load();
        workspace_.selectFromWatchlist();
        setStatus("Loaded " + std::to_string(market_.search("").size()) + " symbols");
    } catch (const std::runtime_error& e) {
        setStatus(e.what(), true);
        return;
    }
    try {
        storage_.loadWatchlists(watchlists_);
        storage_.loadPortfolio(portfolio_);
        canSave_ = true;
        loadSavedSymbols();
    } catch (const std::runtime_error& e) {
        setStatus(std::string(e.what()) + " (saving is off until this is fixed)", true);
    }
}

void TerminalApp::saveAll() {
    if (!canSave_) {
        return;
    }
    try {
        storage_.saveWatchlists(watchlists_);
        storage_.savePortfolio(portfolio_);
    } catch (const std::exception& e) {
        setStatus(std::string("Could not save: ") + e.what(), true);
    }
}

void TerminalApp::runLine(const std::string& line) {
    std::vector<std::string> words = CommandRegistry::splitWords(line);
    if (words.empty()) {
        return;
    }
    // Terminal order, "AAPL DES", becomes "des AAPL", so both orders work.
    const bool secondIsCode = workspace_.isFunctionCode(words.size() == 2 ? words[1] : "") ||
                              (words.size() == 2 && toLower(words[1]) == "gp");
    if (secondIsCode && !registry_.has(words[0])) {
        runLine(words[1] + " " + words[0]);
        return;
    }
    if (toLower(words[0]) == "help") {
        showHelp_ = true;
        return;
    }
    // search and refresh change only what is on screen, not your data, so they are
    // not commands: nothing to undo and nothing to save.
    if (toLower(words[0]) == "search") {
        std::string query;
        for (std::size_t i = 1; i < words.size(); ++i) {
            query += (i > 1 ? " " : "") + words[i];
        }
        search(query);
        return;
    }
    if (toLower(words[0]) == "refresh") {
        refresh();
        return;
    }
    CommandRegistry::Result result = registry_.run(line);
    setStatus(result.message, !result.ok);
    if (!result.ok) {
        return;
    }
    // A watch command shows the list it changed, so the change is visible.
    if (toLower(words[0]) == "watch" && words.size() >= 3) {
        workspace_.showWatchlist(words[2]);
        workspace_.selectFromWatchlist();
    }
    saveAll();  // state changed: write user/ right away
}

bool TerminalApp::handleKey(const Event& event) {
    if (palette_.isOpen()) {
        palette_.handleEvent(event);
        std::string line = palette_.takeSubmitted();
        if (!line.empty()) {
            runLine(line);
        }
        return true;
    }
    if (showHelp_) {
        // While help is open, any key closes it (q never gets here: run() quits first).
        if (event.is_character() || event == Event::Escape || event == Event::Return) {
            showHelp_ = false;
            return true;
        }
        return false;
    }
    if (event == Event::Character('/')) {
        palette_.open();
        return true;
    }
    if (event == Event::Character('?')) {
        showHelp_ = true;
        return true;
    }
    if (event == Event::Character('u')) {
        runLine("undo");
        return true;
    }
    if (event == Event::Escape && workspace_.functionOpen()) {
        workspace_.closeFunction();  // back to the quote and chart
        return true;
    }
    if (event == Event::Character('r')) {
        runLine("refresh");
        return true;
    }
    if (event == Event::Return && workspace_.watchlistHasFocus()) {
        // Enter opens the row under the cursor, which loads it if it is a search result.
        std::string symbol = workspace_.watchlistSymbol();
        if (!symbol.empty()) {
            runLine("quote " + symbol);
        }
        return true;
    }
    if (event == Event::Tab) {
        workspace_.focusNext();
        return true;
    }
    return workspace_.handleEvent(event);
}

Element TerminalApp::renderStatus() const {
    Element message = text(status_) | color(statusIsError_ ? theme::down : Color::Default);
    return hbox({
        message,
        filler(),
        text(market_.sourceLabel()) | color(theme::muted),
    });
}

Element TerminalApp::renderHelp() const {
    // Lambda: one "key   what it does" row with the keys lined up.
    auto row = [](const std::string& key, const std::string& meaning) {
        return hbox({text(key) | color(theme::accent) | size(WIDTH, EQUAL, 26), text(meaning)});
    };
    Element body = vbox({
        row("Tab", "Next panel"),
        row("Up, Down or j, k", "Move the selection"),
        row("Left, Right or h, l", "Switch watchlist"),
        row("Enter", "Open the symbol under the cursor"),
        row("r", "Refresh prices"),
        row("/", "Open the command palette"),
        row("u", "Undo the last command"),
        row("?", "Show or hide this help"),
        row("q", "Save and quit"),
        text(""),
        row("quote SYM, chart SYM", "Show any symbol (fetched live)"),
        row("search NAME", "Find symbols by company name"),
        row("refresh", "Same as r"),
        row("buy SYM QTY", "Simulated buy at the current price"),
        row("sell SYM QTY", "Simulated sell at the current price"),
        row("watch add LIST SYM", "Add to a watchlist (creates it)"),
        row("watch remove LIST SYM", "Remove from a watchlist"),
        row("watch pin LIST SYM", "Move to the top of a watchlist"),
        text(""),
        row("des SYM or SYM des", "Company description"),
        row("hp SYM", "Historical prices"),
        row("cn SYM", "Company news"),
        row("fa SYM", "Financials"),
        row("anr SYM", "Analyst recommendations"),
        row("mkt", "Market overview"),
        row("gp SYM", "Price chart"),
        row("Escape", "Close a function screen"),
        text(""),
        text("Press any key to close") | color(theme::muted),
    });
    return window(text(" Help ") | color(theme::accent), body | color(Color::Default)) |
           color(theme::accent) | clear_under | center;
}

int TerminalApp::run() {
    loadData();
    auto screen = ScreenInteractive::Fullscreen();

    // Captures this: the lambda only runs inside screen.Loop(), while the app is alive.
    auto renderer = Renderer([this] {
        // Below this size the panels cannot fit (the left column alone is 40 wide and the
        // portfolio panel 12 tall), so show one clear message instead of a squashed layout.
        const Dimensions terminal = Terminal::Size();
        if (terminal.dimx < kMinWidth || terminal.dimy < kMinHeight) {
            return vbox({
                       text("Terminal Lite needs at least " + std::to_string(kMinWidth) + " x " +
                            std::to_string(kMinHeight) + " characters."),
                       text("This one is " + std::to_string(terminal.dimx) + " x " +
                            std::to_string(terminal.dimy) + ". Make it larger, or press q to quit.") |
                           color(theme::muted),
                   }) |
                   center;
        }
        Element main = vbox({
            workspace_.render() | flex,
            renderStatus(),
            palette_.render(),
        });
        if (showHelp_) {
            return dbox({main, renderHelp()});
        }
        return main;
    });

    // Captures this and screen by reference: both outlive the loop that calls this lambda.
    auto app = CatchEvent(renderer, [this, &screen](Event event) {
        // q quits, except while typing in the palette, where it is just a letter.
        if (event == Event::Character('q') && !palette_.isOpen()) {
            saveAll();
            screen.Exit();
            return true;
        }
        return handleKey(event);
    });

    screen.Loop(app);
    return 0;
}
