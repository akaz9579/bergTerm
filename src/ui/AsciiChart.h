// Owner: Adib Rouf
// Turns a series of prices into lines of text. A pure function with no FTXUI
// include, so tests can call it directly. ChartPanel (Aman) displays the result.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

// Returns exactly `height` strings, each `width` characters wide, top row first.
// Returns an empty vector when values is empty or width/height is 0.
std::vector<std::string> renderAsciiChart(const std::vector<double>& values, std::size_t width,
                                          std::size_t height);
