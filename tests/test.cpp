#include "Timing.hpp"
#include "Counter.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
static int failures=0;
#define CHECK(x) do { if (!(x)) { std::cerr << "Failed line " << __LINE__ << ": " #x "\n"; ++failures; } } while(false)
int main() {
    using namespace timing;
    for (double t : {240.,360.,480.,1000.}) {
        CHECK(tickMilliseconds(t) && std::abs(*tickMilliseconds(t)-1000/t)<1e-10);
    }
    CHECK(!tickMilliseconds(0)); CHECK(!tickMilliseconds(-1));
    for (int h : {60,120,144,240,360,480,173}) {
        auto f=minimumHz({0,1.0/h}); CHECK(f && *f==static_cast<unsigned>(h));
    }
    CHECK(ticks({0,1.0/240,true,false},240,0)==1);
    CHECK(ticks({0,1.0/240,true,true},240,0)==2);
    CHECK(ticks({0,1.0/240,false,false},240,0)==0);
    CHECK(ticks({0,1.0/240,false,true},240,0)==1);
    CHECK(ticks({0,1.0/240,true,false},240,0.5/240)==1);
    CHECK(ticks({0,0.001,true,false},240,0.002)==0);
    CHECK(ticks({-0.01,0.01,true,false},100,0)==2);
    CHECK(ticks({0,0.01},240,0)==3);
    CHECK(ticks({0,0.01},480,0)==5);
    CHECK(!ticks({0,0},240,0)); CHECK(!minimumHz({2,1}));
    auto w=sweep(0,0,10,0,-2,-1,3,1);
    CHECK(w && std::abs(w->start+.2)<1e-12 && std::abs(w->end-.3)<1e-12);
    CHECK(!sweep(0,5,10,0,-2,-1,3,1));
    Preferences p;
    p.ranges.push_back({300,400}); CHECK(validate(p));
    Counter c; c.reset(p.ranges.size());
    for (auto n : {1,2,3,5,8,11,350,4,6,7,9,10,13,300,400}) CHECK(c.add(p.ranges,n));
    CHECK(c.counts[0]==1 && c.counts[3]==3 && c.counts[4]==3 && c.counts[5]==3 && c.counts[6]==3);
    p.ranges[0].enabled=false; CHECK(!c.add(p.ranges,1));
    CHECK(!c.add(p.ranges,200));
    p.ranges.push_back({399,500}); CHECK(!validate(p));
    p=Preferences{}; p.tps=0; CHECK(!validate(p));
    p=Preferences{}; p.ranges.clear(); CHECK(validate(p));
    std::cout << (failures?"FAIL":"PASS") << " (" << failures << " failures)\n";
    return failures?EXIT_FAILURE:EXIT_SUCCESS;
}
