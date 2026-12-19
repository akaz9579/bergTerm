// Owner: Raby Meelar
// Design pattern: Observer.
// Anything that wants to know when the portfolio changes implements this and
// registers with PortfolioManager::addObserver().
#pragma once

class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void onPortfolioChanged() = 0;
};
