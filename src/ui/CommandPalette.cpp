// Owner: Aman Kazi
#include "ui/CommandPalette.h"

#include <utility>

#include "ui/Theme.h"

using namespace ftxui;

void CommandPalette::open() {
    open_ = true;
    text_.clear();
}

void CommandPalette::close() {
    open_ = false;
}

bool CommandPalette::isOpen() const {
    return open_;
}

bool CommandPalette::handleEvent(const Event& event) {
    if (!open_) {
        return false;
    }
    if (event == Event::Escape) {
        close();
    } else if (event == Event::Return) {
        submitted_ = text_;
        text_.clear();
        close();
    } else if (event == Event::Backspace) {
        // A non-ASCII character is several bytes; continuation bytes look like 10xxxxxx.
        // Remove them and then the first byte, so a whole character goes at once.
        while (!text_.empty() && (static_cast<unsigned char>(text_.back()) & 0xC0) == 0x80) {
            text_.pop_back();
        }
        if (!text_.empty()) {
            text_.pop_back();
        }
    } else if (event.is_character()) {
        text_ += event.character();
    }
    // While open, the palette takes every key so nothing leaks to the panels.
    return true;
}

std::string CommandPalette::takeSubmitted() {
    // Move the line out: the caller gets it and submitted_ is left empty.
    std::string line = std::move(submitted_);
    submitted_.clear();
    return line;
}

Element CommandPalette::render() const {
    if (!open_) {
        return text("/ commands   Tab next panel   r refresh   u undo   Esc close screen   ? help   q quit") | color(theme::muted);
    }
    return hbox({
        text("/ ") | color(theme::accent),
        text(text_),
        text(" ") | inverted,  // block cursor
        filler(),
        text("Enter run   Esc cancel") | color(theme::muted),
    });
}
