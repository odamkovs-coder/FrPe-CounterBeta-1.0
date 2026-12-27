#pragma once
#include <cstdint>
#include <optional>
namespace timing {
struct Window { double start, end; bool includeStart = true, includeEnd = false; }; // seconds
std::optional<double> tickMilliseconds(double tps);
std::optional<std::uint64_t> ticks(Window w, double tps, double phase);
std::optional<std::uint64_t> minimumHz(Window w);
// Linear swept point against an axis-aligned rectangle, relative to t=0.
std::optional<Window> sweep(double x, double y, double vx, double vy,
                            double left, double bottom, double right, double top);
}
