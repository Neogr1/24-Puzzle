#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <utility>
namespace p24look {
// Bounds for all horizons 0..depth. A constrained subtree may exclude only
// the immediate inverse. Publish/cache only an unconstrained root result.
// A shortest solution is simple, hence never needs an immediate reversal.
template<class Board,class Eval>
std::array<int,5> bounds(Board& b,int z,int previous,int depth,Eval& eval,uint64_t& calls){
    if(depth<0||depth>4)throw std::invalid_argument("lookahead depth");
    int h=eval(b);++calls;std::array<int,5> result{};result.fill(h);
    if(!depth||!h)return result;
    std::array<int,5> best{};best.fill(1000000);
    for(int q:{z-5,z+5,z-1,z+1}){
        if(q<0||q>=25||q==previous||((q==z-1||q==z+1)&&q/5!=z/5))continue;
        std::swap(b[z],b[q]);auto child=bounds(b,q,z,depth-1,eval,calls);std::swap(b[z],b[q]);
        for(int i=1;i<=depth;++i)best[i]=std::min(best[i],1+child[i-1]);
    }
    for(int i=1;i<=depth;++i)result[i]=std::max(result[i-1],best[i]);
    return result;
}
}
