// Owner: Aman Kazi
// The bottom-bar text input opened with "/". It only collects a line of text;
// CommandRegistry decides what the line means.
#pragma once

#include <string>

#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

class CommandPalette {
public:
    void open();
    void close();
    bool isOpen() const;

    // Typing, Backspace, Enter (submit) and Escape (close). Returns true if the key was used.
    bool handleEvent(const ftxui::Event& event);

    // Returns the line submitted with Enter and clears it; "" if nothing was submitted.
    std::string takeSubmitted();

    ftxui::Element render() const;

private:
    bool open_ = false;
    std::string text_;
    std::string submitted_;
};
