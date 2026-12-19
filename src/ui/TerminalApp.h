// Owner: Aman Kazi
// The whole running app: owns the services, the workspace and the palette,
// registers the palette commands, runs the FTXUI loop, and routes keys.
#pragma once

#include <memory>
#include <string>

#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "commands/CommandRegistry.h"
#include "core/IDataSource.h"
#include "core/IResearchSource.h"
#include "core/MarketDataService.h"
#include "core/PortfolioManager.h"
#include "core/ResearchService.h"
#include "core/WatchlistManager.h"
#include "storage/StorageRepository.h"
#include "ui/CommandPalette.h"
#include "ui/Workspace.h"

class TerminalApp {
public:
    // unique_ptr by value: main hands over ownership of both sources, which move into market_ and research_.
    TerminalApp(std::unique_ptr<IDataSource> source, std::unique_ptr<IResearchSource> research,
                std::string userDir, double startingCash);

    // The panels and commands hold references into this object, so it must never be copied.
    TerminalApp(const TerminalApp&) = delete;
    TerminalApp& operator=(const TerminalApp&) = delete;

    int run();  // blocks until the user quits; returns the process exit code

private:
    void registerCommands();                   // fills registry_ with one factory per verb
    void loadData();                           // fills the services; errors go to the status line
    void saveAll();                            // writes user/; errors go to the status line
    void runLine(const std::string& line);     // one submitted palette line
    // Makes sure a quote is loaded, fetching it live if needed. Throws
    // invalid_argument for an unknown symbol, runtime_error if the fetch fails.
    void requireQuote(const std::string& symbol);
    void search(const std::string& query);     // "search QUERY": results go to the watchlist panel
    void refresh();                            // "refresh" or r: fetches every loaded quote again
    // Loads quotes for saved watchlist and portfolio symbols the start list does not have.
    void loadSavedSymbols();
    bool handleKey(const ftxui::Event& event); // global keys first, then the workspace
    ftxui::Element renderStatus() const;
    ftxui::Element renderHelp() const;
    // Shows a message in the status line. Absolute paths inside it are shortened to
    // paths relative to the project folder, so the actual problem fits on screen.
    void setStatus(const std::string& message, bool isError = false);

    // Members by value: the app owns all of them.
    // Order matters. Members are built top to bottom and destroyed bottom to top,
    // so the services exist before workspace_ (whose panels hold references to
    // them) and are destroyed after it.
    MarketDataService market_;
    ResearchService research_;
    WatchlistManager watchlists_;
    PortfolioManager portfolio_;
    StorageRepository storage_;
    Workspace workspace_;
    CommandPalette palette_;
    // Declared after the services: its commands hold references to them, so it is destroyed first.
    CommandRegistry registry_;
    std::string status_;          // the message in the status line
    bool statusIsError_ = false;  // errors are shown in the down colour
    bool showHelp_ = false;       // "?" toggles the help overlay
    // False until user/ loads cleanly, so a bad file is never overwritten with empty data.
    bool canSave_ = false;
    std::string projectRoot_;     // the folder holding user/, with a trailing slash
};
