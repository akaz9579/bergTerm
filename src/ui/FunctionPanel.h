// Owner: Aman Kazi
// A function screen (DES, HP, CN, FA, ANR, MKT): fills the right side of the
// workspace in place of the quote and chart, like a terminal function.
// Workspace owns one of each and shows them through this base class
// (polymorphism), so adding a screen does not change Workspace's drawing code.
#pragma once

#include <string>

#include "ui/IPanel.h"

class FunctionPanel : public IPanel {
public:
    // The function code the user types, for example "DES".
    virtual std::string code() const = 0;

    // Gets the data for this symbol ("" for MKT, which has none) and keeps a copy
    // for render(). It may fetch over the network, so Workspace calls it once
    // when the screen opens, never from render(). Throws std::runtime_error
    // with a short reason if the data cannot be had; the screen then stays as it was.
    virtual void load(const std::string& symbol) = 0;
};
