#include "Timing.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace timing {
static bool positive(double x) { return std::isfinite(x) && x > 0; }
static bool valid(Window w) {
    return std::isfinite(w.start) && std::isfinite(w.end) && w.end > w.start;
}
// Snap only within a few floating point ulps of an integer. The input itself
// remains an estimate when derived from game geometry.
static long double snap(long double x) {
    auto n = std::round(x);
    auto tol = 8 * std::numeric_limits<double>::epsilon() * std::max(1.0L, std::abs(x));
    return std::abs(x - n) <= tol ? n : x;
}
std::optional<double> tickMilliseconds(double tps) {
    if (!positive(tps) || !std::isfinite(1000 / tps)) return {};
    return 1000 / tps;
}
std::optional<std::uint64_t> ticks(Window w, double tps, double phase) {
    if (!valid(w) || !positive(tps) || !std::isfinite(phase)) return {};
    auto a = snap((static_cast<long double>(w.start) - phase) * tps);
    auto b = snap((static_cast<long double>(w.end) - phase) * tps);
    // Restrict integer coordinates to the exactly representable double range.
    if (!std::isfinite(a) || !std::isfinite(b) || std::abs(a) > 0x1p52L || std::abs(b) > 0x1p52L) return {};
    auto first = w.includeStart ? std::ceil(a) : std::floor(a) + 1;
    auto last = w.includeEnd ? std::floor(b) : std::ceil(b) - 1;
    return static_cast<std::uint64_t>(std::max(0.0L, last - first + 1));
}
std::optional<std::uint64_t> minimumHz(Window w) {
    if (!valid(w)) return {};
    auto n = std::ceil(snap(1.0L / (static_cast<long double>(w.end) - w.start)));
    if (!std::isfinite(n) || n < 1 || n > 0x1p52L) return {};
    return static_cast<std::uint64_t>(n);
}
std::optional<Window> sweep(double x, double y, double vx, double vy,
                            double l, double b, double r, double t) {
    for (double v : {x,y,vx,vy,l,b,r,t}) if (!std::isfinite(v)) return {};
    if (r <= l || t <= b) return {};
    double lo = -std::numeric_limits<double>::infinity(), hi = -lo;
    auto axis = [&](double p, double v, double min, double max) {
        if (v == 0) return p > min && p < max;
        double a = (min-p)/v, z = (max-p)/v;
        if (a > z) std::swap(a,z);
        lo = std::max(lo,a); hi = std::min(hi,z);
        return hi > lo;
    };
    if (!axis(x,vx,l,r) || !axis(y,vy,b,t) || !std::isfinite(lo) || !std::isfinite(hi) || hi <= lo) return {};
    return Window{lo,hi,false,false};
}
}
