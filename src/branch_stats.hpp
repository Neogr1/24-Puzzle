#pragma once
#include <cstdint>
#include <stdexcept>
namespace p24 {
struct BranchCounts {
    uint64_t expanded=0,legal=0,inverse=0,duplicate=0,bound=0,fresh=0,better=0;
    static constexpr unsigned degree(int z){return 4-(z/5==0||z/5==4)-(z%5==0||z%5==4);}
    void add(int z,bool parent,unsigned dup,unsigned cut,unsigned new_state,unsigned improved){
        ++expanded;legal+=degree(z);inverse+=parent;duplicate+=dup;bound+=cut;fresh+=new_state;better+=improved;
    }
    bool valid()const{return legal>=inverse&&legal-inverse==duplicate+bound+fresh+better&&inverse<=expanded&&legal>=2*expanded&&legal<=4*expanded;}
};
}
