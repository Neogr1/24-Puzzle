#pragma once
#include <array>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <vector>
namespace p24 {
// Fixed-goal PDB reuse. Never use ungated reverse lookups as lower bounds.
class DualPartition {
    std::vector<uint32_t> components;
    static int distance(int a,int b){return std::abs(a/5-b/5)+std::abs(a%5-b%5);}
public:
    explicit DualPartition(const std::vector<std::vector<int>>& groups){
        uint32_t covered=0;
        for(const auto& g:groups){
            uint32_t mask=0;
            for(int i:g){if(i<0||i>=24||(covered&(1u<<i)))throw std::invalid_argument("invalid dual partition");covered|=1u<<i;mask|=1u<<i;}
            if(g.empty()||g.size()>7)throw std::invalid_argument("invalid dual group size");
            uint32_t seen=1u<<24;
            std::array<int,25> q{};int n=1;q[0]=24;
            for(int j=0;j<n;++j)for(int i=0;i<25;++i)
                if(distance(q[j],i)==1&&!((seen|mask)&(1u<<i))){seen|=1u<<i;q[n++]=i;}
            components.push_back(seen);
        }
        if(covered!=((1u<<24)-1))throw std::invalid_argument("dual requires a complete partition");
    }
    template<class Lookup>
    int eval(const std::array<uint8_t,25>& b,int z,const std::vector<std::vector<int>>& groups,Lookup lookup) const {
        // All original real occupants are counted exactly once; cell 24 is not in a group.
        int sum=b[24]==24?0:distance(24,b[24]);
        for(size_t g=0;g<groups.size();++g){
            uint64_t key=0;int md=0;
            for(int i:groups[g]){const int t=b[i];key=(key<<5)|t;if(t!=24)md+=distance(i,t);}
            // Reversed, relabelled path has initial physical blank at 24.
            // Its final blank z can reach 24 at zero pattern cost iff in this component.
            sum+=(components[g]&(1u<<z))?lookup(g,key,md,24):md;
        }
        return sum;
    }
};
}
