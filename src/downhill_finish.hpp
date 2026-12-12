#pragma once
#include "puzzle.hpp"
#include <chrono>
#include <string>
namespace p24 {
// A bounded suffix probe; unsuccessful probes do not prune anything.
// Exact move cost is retained. MD decreases by one on every downhill move.
inline bool finish_suffix(Board& b,int z,int distance,int remaining,int previous,
                          unsigned& fuel,std::string& path,
                          std::chrono::steady_clock::time_point deadline,uint64_t& expanded){
    if(!distance)return b==goal();
    if(!fuel||remaining<distance||std::chrono::steady_clock::now()>=deadline)return false;
    --fuel;++expanded;
    // Prefer downhill moves, then allow uphill moves only within the actual length budget.
    for(int uphill=0;uphill<=1;++uphill){
        if(uphill&&remaining<distance+2)break;
        for(int m=0;m<4;++m){
            if(previous!=255&&m==(previous^1))continue;
            int q=neighbor(z,m);if(q<0)continue;
            int delta=md(b[q],z)-md(b[q],q);
            if(delta!=(uphill?1:-1))continue;
            std::swap(b[z],b[q]);path.push_back(LABEL[m]);
            bool ok=finish_suffix(b,q,distance+delta,remaining-1,m,fuel,path,deadline,expanded);
            std::swap(b[z],b[q]);
            if(ok)return true;
            path.pop_back();
            if(!fuel)return false;
        }
    }
    return false;
}
}
