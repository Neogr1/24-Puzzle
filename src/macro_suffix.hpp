#pragma once
#include "puzzle.hpp"
#include <chrono>
namespace p24 {
// A bounded goal-reaching macro, not a heuristic lower bound. Every move is real.
using MacroClock=std::chrono::steady_clock;
inline bool macro_suffix_dfs(Board& b,int z,int distance,unsigned up,unsigned prev,
                             unsigned cap,unsigned& visited,MacroClock::time_point deadline,std::string& path){
    if(visited>=cap||((visited&31u)==0&&MacroClock::now()>=deadline))return false;
    ++visited;
    if(!distance)return b==goal();
    for(int phase=0;phase<=int(up>0);++phase){
        for(unsigned m=0;m<4;++m){
            if(prev<4&&m==(prev^1))continue;
            int q=neighbor(z,int(m));if(q<0)continue;
            int delta=md(b[q],z)-md(b[q],q);
            if(delta!=(phase?1:-1))continue;
            std::swap(b[z],b[q]);path+=LABEL[m];
            bool ok=macro_suffix_dfs(b,q,distance+delta,up-unsigned(phase),m,cap,visited,deadline,path);
            std::swap(b[z],b[q]);
            if(ok)return true;
            path.pop_back();
            if(visited>=cap)return false;
        }
    }
    return false;
}
inline bool macro_suffix(const Board& b,int distance,unsigned up,unsigned cap,
                         MacroClock::time_point deadline,std::string& path,unsigned& visited){
    auto copy=b;path.clear();visited=0;
    // Prefer a zero-detour suffix globally before trying the one-up variant.
    if(macro_suffix_dfs(copy,blank(copy),distance,0,255,cap,visited,deadline,path))return true;
    if(up&&visited<cap&&MacroClock::now()<deadline)
        return macro_suffix_dfs(copy,blank(copy),distance,up,255,cap,visited,deadline,path);
    return false;
}
}
