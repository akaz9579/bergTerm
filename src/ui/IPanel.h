// Owner: Aman Kazi
// One area of the workspace. Workspace keeps a list of IPanel* and calls these
// virtual functions without knowing which concrete panel it is (polymorphism).
// A panel returns only its contents; Workspace draws the border and title, so
// borders are never nested.
#pragma once

#include <string>

#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

class IPanel {
public:
    virtual ~IPanel() = default;

    virtual std::string title() const = 0;

    // Not const: ChartPanel's render asks MarketDataService::history(), which caches.
    virtual ftxui::Element render(bool focused) = 0;

    // Returns true if the panel used the key, false to let Workspace handle it.
    virtual bool handleEvent(const ftxui::Event& event) = 0;
};
