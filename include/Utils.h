// Utils.h - inline helpers and user-defined stream manipulators
#ifndef RELIEF_UTILS_H
#define RELIEF_UTILS_H

#include <cmath>
#include <iomanip>
#include <ostream>
#include <string>

namespace ReliefOps {

struct GeoPoint {
    double latitude;
    double longitude;
};

// Unit I: inline utility for quick distance calculation (flat-earth approximation)
inline double distanceKm(const GeoPoint& a, const GeoPoint& b) {
    const double kmPerDegree = 111.0;
    const double toRadians = 3.14159265358979 / 180.0;
    const double dy = (b.latitude - a.latitude) * kmPerDegree;
    const double dx = (b.longitude - a.longitude) * kmPerDegree *
                      std::cos(a.latitude * toRadians);
    return std::sqrt(dx * dx + dy * dy);
}

// Unit I: inline utility for payload calculation
inline double payloadKg(int units, double unitWeightKg) {
    return units * unitWeightKg;
}

// Unit IV: user-defined manipulator with an argument -> cout << column("abc", 10)
struct Column {
    std::string text;
    int width;
};

inline Column column(const std::string& text, int width) {
    Column c = {text, width};
    return c;
}

inline std::ostream& operator<<(std::ostream& os, const Column& c) {
    std::string t = c.text;
    if (static_cast<int>(t.size()) >= c.width) t = t.substr(0, c.width - 1);
    const std::ios::fmtflags old = os.flags();
    os << std::left << std::setw(c.width) << t;
    os.flags(old);
    return os;
}

// Unit IV: user-defined manipulator without arguments -> cout << tableRule
inline std::ostream& tableRule(std::ostream& os) {
    return os << std::string(78, '-') << '\n';
}

// Formats a number with a fixed number of decimal places
std::string number(double value, int decimals = 1);

}  // namespace ReliefOps

#endif
