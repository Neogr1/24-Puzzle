#pragma once
#include <array>
#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <vector>
#include "dual_cover.hpp"
namespace p24 {
// Fixed-goal PDB reuse. Never use ungated reverse lookups as lower bounds.
class DualPartition {
    std::vector<uint32_t> components;
    std::vector<std::array<int,25>> penalties;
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
    // Requires exact blank-aware distances, not blank-minimized base PDBs.
    template<class Lookup>
    void prepare_correction(const std::vector<std::vector<int>>& groups,Lookup lookup){
        penalties.assign(groups.size(),{});
        for(size_t g=0;g<groups.size();++g){
            uint32_t mask=0;uint64_t id=0;
            for(int t:groups[g]){mask|=1u<<t;id=(id<<5)|t;}
            for(int z=0;z<25;++z){
                if(mask&(1u<<z)){penalties[g][z]=-1;continue;}
                int p=components[g]&(1u<<z)?0:lookup(g,id,0,z);
                if(p<0||p>=255)throw std::logic_error("invalid exact correction");
                penalties[g][z]=p;
            }
        }
    }
    template<class Lookup>
    std::vector<DualResidual> residuals(const std::array<uint8_t,25>& b,int z,const std::vector<std::vector<int>>& groups,Lookup lookup,bool corrected=true) const {
        if(corrected&&penalties.size()!=groups.size())throw std::logic_error("dual correction not prepared");
        std::vector<DualResidual> out;out.reserve(groups.size());
        for(size_t g=0;g<groups.size();++g){
            int p=corrected?penalties[g][z]:((components[g]&(1u<<z))?0:-1);
            if(p<0)continue;
            uint64_t id=0;uint32_t mask=0;int m=0;
            for(int i:groups[g]){int t=b[i];id=(id<<5)|t;mask|=1u<<t;m+=distance(i,t);}
            out.push_back({mask,std::max(0,lookup(g,id,m,24)-p-m)});
        }
        return out;
    }
    template<class Lookup>
    int eval_corrected(const std::array<uint8_t,25>& b,int z,const std::vector<std::vector<int>>& groups,Lookup lookup) const {
        if(penalties.size()!=groups.size())throw std::logic_error("dual correction not prepared");
        int sum=b[24]==24?0:distance(24,b[24]);
        for(size_t g=0;g<groups.size();++g){
            uint64_t key=0;int md=0;
            for(int i:groups[g]){int t=b[i];key=(key<<5)|t;if(t!=24)md+=distance(i,t);}
            int p=penalties[g][z];
            if(p>=0){int v=lookup(g,key,md,24)-p;if(v>md)md=v;}
            sum+=md;
        }
        return sum;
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
