#pragma once
#include <array>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <stdexcept>
namespace p24 {
struct DualResidual {uint32_t tiles;int value;};
// Exact maximum disjoint residual cover for a pair of partitions. Within each
// side groups are disjoint. Enumerate only positive dual residuals.
inline int mixed_dual_residual(const std::vector<DualResidual>& regular,const std::vector<DualResidual>& dual){
    if(regular.size()>24||dual.size()>24)throw std::invalid_argument("too many cover groups");
    struct Choice {uint32_t conflicts;int gain;};std::vector<Choice> choices;
    int total=0;for(auto r:regular)total+=r.value;
    for(auto d:dual)if(d.value>0){uint32_t mask=0;for(size_t i=0;i<regular.size();++i)if(regular[i].value>0&&(d.tiles&regular[i].tiles))mask|=1u<<i;choices.push_back({mask,d.value});}
    int best=total;
    auto search=[&](auto&& self,size_t at,uint32_t removed,int value)->void{
        if(at==choices.size()){best=std::max(best,value);return;}
        self(self,at+1,removed,value);
        auto c=choices[at];uint32_t add=c.conflicts&~removed;int loss=0;
        for(size_t i=0;i<regular.size();++i)if(add&(1u<<i))loss+=regular[i].value;
        self(self,at+1,removed|c.conflicts,value+c.gain-loss);
    };
    search(search,0,0,total);return best;
}
}
