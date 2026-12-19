// Owner: Aman Kazi
// Number formatting shared by the panels, so prices look the same everywhere.
#pragma once

#include <string>

namespace format {

std::string price(double value);    // 1234.5   -> "1,234.50"
std::string signedNumber(double value);  // 1.2 -> "+1.20", -1.2 -> "-1.20"
std::string percent(double value);  // 1.234    -> "+1.23%"

}  // namespace format
