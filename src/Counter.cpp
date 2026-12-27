#include "Counter.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
bool validate(Preferences& p) {
    if (!std::isfinite(p.tps) || p.tps <= 0 || !std::isfinite(1000 / p.tps)) return false;
    std::sort(p.ranges.begin(), p.ranges.end(), [](auto a, auto b){ return a.min < b.min; });
    for (std::size_t i=0;i<p.ranges.size();++i) {
        auto r=p.ranges[i];
        if (r.min > r.max || r.max > (1ULL<<52) || (i && p.ranges[i-1].max >= r.min)) return false;
    }
    return true;
}
std::string rangeName(Range r) {
    return std::to_string(r.min) + (r.min == r.max ? "" : "-" + std::to_string(r.max));
}
void Counter::reset(std::size_t n) { counts.assign(n,0); }
void Counter::addRange() { counts.push_back(0); }
std::optional<std::size_t> Counter::add(std::vector<Range> const& ranges, std::uint64_t n) {
    for (std::size_t i=0;i<ranges.size() && i<counts.size();++i) {
        auto r=ranges[i];
        if (r.enabled && n>=r.min && n<=r.max) {
            if (counts[i] != std::numeric_limits<std::uint64_t>::max()) ++counts[i];
            return i;
        }
    }
    return {};
}
