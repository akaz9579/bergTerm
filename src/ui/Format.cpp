// Owner: Aman Kazi
#include "ui/Format.h"

#include <cmath>
#include <iomanip>
#include <sstream>

namespace format {

namespace {

// Rounds to cents and turns -0.00 into 0.00, so tiny negatives do not print a minus sign.
double toCents(double value) {
    double rounded = std::round(value * 100.0) / 100.0;
    return rounded == 0.0 ? 0.0 : rounded;
}

std::string twoDecimals(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

}  // namespace

std::string price(double value) {
    const double cents = toCents(value);
    std::string digits = twoDecimals(std::fabs(cents));

    // Insert a comma every three digits to the left of the decimal point.
    std::size_t point = digits.find('.');
    for (int i = static_cast<int>(point) - 3; i > 0; i -= 3) {
        digits.insert(static_cast<std::size_t>(i), ",");
    }
    return cents < 0 ? "-" + digits : digits;
}

std::string signedNumber(double value) {
    const double cents = toCents(value);
    return (cents < 0 ? "" : "+") + twoDecimals(cents);
}

std::string percent(double value) {
    return signedNumber(value) + "%";
}

}  // namespace format
