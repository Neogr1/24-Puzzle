#pragma once
#include "puzzle.hpp"
#include <chrono>
namespace p24 {
// Bounded monotone suffix search. Each real blank move decreases MD by one.
// A successful suffix has optimal length from this state, not necessarily from root.
// Exhaustion or timeout is NOT a proof of unsolvability or a new lower bound.
inline bool downhill_finish(Board& b,int z,int remaining,unsigned previous,
        unsigned& budget,uint64_t& visits,std::string& suffix,
        std::chrono::steady_clock::time_point deadline){
    if(!budget)return false;
    --budget;++visits;
    if((visits&31u)==1u&&std::chrono::steady_clock::now()>=deadline)return false;
    if(!remaining)return b==goal();
    for(int priority=0;priority<2;++priority)for(unsigned m=0;m<4;++m){
        if(previous<4&&m==(previous^1u))continue;
        const int q=neighbor(z,int(m));if(q<0)continue;
        const int tile=b[q];
        if((tile==z)!=(priority==0)||md(tile,z)>=md(tile,q))continue;
        std::swap(b[z],b[q]);suffix+=LABEL[m];
        const bool found=downhill_finish(b,q,remaining-1,m,budget,visits,suffix,deadline);
        std::swap(b[z],b[q]);
        if(found)return true;
        suffix.pop_back();
        if(!budget)return false;
    }
    return false;
}
}
