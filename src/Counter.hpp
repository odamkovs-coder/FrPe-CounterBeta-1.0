#pragma once
#include <cstdint>
#include <vector>
#include <optional>
#include <string>
struct Range { std::uint64_t min, max; bool enabled = true; };
struct Preferences {
    double tps = 240;
    bool counter = true, info = true;
    std::vector<Range> ranges{{1,1},{2,2},{3,3},{4,6},{7,9},{10,13}};
};
bool validate(Preferences& p);
std::string rangeName(Range r);
struct Counter {
    std::vector<std::uint64_t> counts;
    void reset(std::size_t n);
    void addRange();
    std::optional<std::size_t> add(std::vector<Range> const& ranges, std::uint64_t ticks);
};
