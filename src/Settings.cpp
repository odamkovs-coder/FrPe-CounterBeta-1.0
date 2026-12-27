#include "Settings.hpp"
#include <Geode/Geode.hpp>
#include <sstream>
#include <limits>
using namespace geode::prelude;
static Preferences prefs;
static Counter counter;
Preferences& preferences() { return prefs; }
Counter& sessionCounter() { return counter; }
void loadPreferences() {
    prefs = Preferences{};
    auto raw = Mod::get()->getSavedValue<std::string>("preferences-v1", "");
    if (raw.empty()) return;
    std::istringstream in(raw);
    Preferences candidate;
    std::size_t n;
    int c, info;
    if (!(in >> candidate.tps >> c >> info >> n) || (c != 0 && c != 1) ||
        (info != 0 && info != 1) || n > raw.size()) return;
    candidate.counter = c; candidate.info = info; candidate.ranges.clear();
    for (std::size_t i=0;i<n;++i) {
        Range r{}; int enabled;
        if (!(in >> r.min >> r.max >> enabled) || (enabled != 0 && enabled != 1)) return;
        r.enabled = enabled; candidate.ranges.push_back(r);
    }
    in >> std::ws;
    if (!in.eof() || !validate(candidate)) return;
    prefs = std::move(candidate);
}
void savePreferences() {
    std::ostringstream out;
    out.precision(std::numeric_limits<double>::max_digits10);
    out << prefs.tps << ' ' << prefs.counter << ' ' << prefs.info << ' ' << prefs.ranges.size();
    for (auto r : prefs.ranges) out << ' ' << r.min << ' ' << r.max << ' ' << r.enabled;
    Mod::get()->setSavedValue("preferences-v1", out.str());
}
void applyPreferences(Preferences const& p) {
    // Keep counts for unchanged intervals when editing or toggling visibility.
    Counter next; next.reset(p.ranges.size());
    for (std::size_t i=0;i<p.ranges.size();++i)
        for (std::size_t j=0;j<prefs.ranges.size() && j<counter.counts.size();++j)
            if (p.ranges[i].min == prefs.ranges[j].min && p.ranges[i].max == prefs.ranges[j].max)
                next.counts[i] = counter.counts[j];
    prefs = p; counter = std::move(next); savePreferences();
}
$on_mod(Loaded) { loadPreferences(); }
