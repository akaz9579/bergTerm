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

std::string compact(double value) {
    const double size = std::fabs(value);
    const std::string sign = value < 0 ? "-" : "";
    // Each threshold is where the smaller unit would round up to "1000.00", so
    // 999,996,000 prints "1.00B", not "1000.00M".
    if (size >= 999.995e9) return sign + twoDecimals(size / 1e12) + "T";
    if (size >= 999.995e6) return sign + twoDecimals(size / 1e9) + "B";
    if (size >= 999999.5) return sign + twoDecimals(size / 1e6) + "M";
    std::string whole = price(std::round(value));
    return whole.substr(0, whole.find('.'));  // drop the ".00"
}

}  // namespace format
