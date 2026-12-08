#pragma once
#include <cstdint>
#include <initializer_list>
#include <utility>
namespace p24look {
// A proof of distance >= target, not an estimate. Only unrestricted root
// results may be cached. Short circuit at a single unproved branch.
template<class Board,class Eval>
bool threshold(Board& b,int z,int previous,int depth,int target,int h,Eval& eval,uint64_t& calls){
    if(h>=target)return true;
    if(!depth||!h)return false;
    for(int q:{z-5,z+5,z-1,z+1}){
        if(q<0||q>=25||q==previous||((q==z-1||q==z+1)&&q/5!=z/5))continue;
        std::swap(b[z],b[q]);int v=eval(b);++calls;
        bool proved=threshold(b,q,z,depth-1,target-1,v,eval,calls);
        std::swap(b[z],b[q]);if(!proved)return false;
    }
    return true;
}
}
