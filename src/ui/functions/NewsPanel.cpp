// Owner: Aman Kazi
#include "ui/functions/NewsPanel.h"

#include <utility>

#include "core/ResearchService.h"
#include "ui/Theme.h"

using namespace ftxui;

NewsPanel::NewsPanel(ResearchService& research, MarketDataService& market)
    : research_(research), market_(market) {}

std::string NewsPanel::code() const {
    return "CN";
}

void NewsPanel::load(const std::string& symbol) {
    // Copy first: if news() throws, the old snapshot is still intact.
    std::vector<NewsItem> fresh = research_.news(symbol);
    items_ = std::move(fresh);
    symbol_ = symbol;
    cursor_ = 0;
}

std::string NewsPanel::title() const {
    return "CN " + symbol_ + "  Company news";
}

Element NewsPanel::render(bool focused) {
    (void)market_;  // same constructor as every screen; this one does not need prices
    if (items_.empty()) {
        return text("No recent stories for " + symbol_) | color(theme::muted);
    }
    if (cursor_ >= items_.size()) {
        cursor_ = items_.size() - 1;
    }

    Elements stories;
    for (std::size_t i = 0; i < items_.size(); ++i) {
        const NewsItem& item = items_[i];
        Element headline = paragraph(item.title);
        if (i == cursor_) {
            headline = focused ? (headline | inverted) : (headline | bold);
        }
        Element story = vbox({
            hbox({text(item.date) | color(theme::muted), text("  "),
                  text(item.publisher) | color(theme::accent)}),
            headline,
            text(""),
        });
        // focus keeps the selected story on screen when the list is taller than the panel.
        stories.push_back(i == cursor_ ? story | focus : story);
    }

    const std::string& link = items_[cursor_].link;
    return vbox({
        vbox(std::move(stories)) | vscroll_indicator | yframe | flex,
        separatorLight() | color(theme::border),
        paragraph(link.empty() ? "No link for this story" : link) | color(theme::muted),
    });
}

bool NewsPanel::handleEvent(const Event& event) {
    if (items_.empty()) {
        return false;
    }
    if (event == Event::ArrowDown || event == Event::Character('j')) {
        if (cursor_ + 1 < items_.size()) ++cursor_;
        return true;
    }
    if (event == Event::ArrowUp || event == Event::Character('k')) {
        if (cursor_ > 0) --cursor_;
        return true;
    }
    return false;
}
