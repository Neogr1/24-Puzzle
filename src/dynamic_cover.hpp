#pragma once
#include "puzzle.hpp"

namespace p24 {
// Max over fixed disjoint cost partitions. Uncovered tiles contribute MD.
// Residuals are exact pattern distances minus the MD of the same tiles.
class DynamicCover {
    struct Cover {std::array<uint8_t,4> ids{};uint8_t count=0;};
    std::vector<Cover> covers;
    size_t count=0;
public:
    using Values=std::array<int,16>;
    void build(const std::vector<uint32_t>& masks){
        if(masks.empty()||masks.size()>16)throw std::invalid_argument("dynamic cover requires 1..16 masks");
        for(auto m:masks)if(std::popcount(m)!=6||(m>>BLANK))throw std::invalid_argument("dynamic cover requires six numbered tiles per group");
        count=masks.size();covers.clear();
        // At most 16 masks: enumeration occurs once at model initialization.
        for(uint32_t subset=1;subset<(1u<<count);++subset){
            uint32_t used=0;Cover c;bool valid=true;
            for(size_t i=0;i<count;++i)if(subset&(1u<<i)){
                if(used&masks[i]){valid=false;break;}
                used|=masks[i];c.ids[c.count++]=uint8_t(i);
            }
            if(!valid)continue;
            bool maximal=true;
            for(auto m:masks)if(!(used&m)){maximal=false;break;}
            if(maximal)covers.push_back(c);
        }
        if(covers.empty())throw std::logic_error("no dynamic covers");
    }
    size_t size()const{return covers.size();}
    size_t patterns()const{return count;}
    int residual(const Values& v)const{
        int best=0;
        for(const auto& c:covers){
            int sum=v[c.ids[0]]+v[c.ids[1]]+v[c.ids[2]];
            // All supported partitions have a maximal cover of at least three
            // patterns. Handle arbitrary masks with smaller maximal covers too.
            if(c.count==4)sum+=v[c.ids[3]];
            else if(c.count<3){sum=0;for(int i=0;i<c.count;++i)sum+=v[c.ids[i]];}
            best=std::max(best,sum);
        }
        return best;
    }
};
inline void test_dynamic_cover(){
    for(const auto& name:{"6666","6666b"}){
        auto groups=partition(name);std::vector<uint32_t> masks;
        for(int s=0;s<2;++s)for(const auto& g:groups){
            uint32_t mask=0;for(int t:g)mask|=1u<<(s?transpose(t):t);masks.push_back(mask);
        }
        DynamicCover cover;cover.build(masks);
        // Compare against an independent exhaustive subset search, including
        // non-maximal sets. Residuals are nonnegative.
        uint32_t rng=0x24c0ffee;
        for(int n=0;n<1000;++n){
            DynamicCover::Values v{};for(size_t i=0;i<masks.size();++i){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;v[i]=int(rng%8)*2;}
            int expected=0;
            for(uint32_t subset=0;subset<(1u<<masks.size());++subset){
                uint32_t used=0;int sum=0;bool ok=true;
                for(size_t i=0;i<masks.size();++i)if(subset&(1u<<i)){
                    if(used&masks[i]){ok=false;break;}used|=masks[i];sum+=v[i];
                }
                if(ok)expected=std::max(expected,sum);
            }
            if(cover.residual(v)!=expected)throw std::logic_error("dynamic cover subset mismatch");
        }
        if(std::string(name)=="6666"&&cover.size()!=10)throw std::logic_error("6666 cover count mismatch");
    }
}
}
