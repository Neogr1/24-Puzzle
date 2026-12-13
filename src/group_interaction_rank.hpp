#pragma once
#include "beam_chain_rank.hpp"
namespace p24 {
struct GroupInteraction {
    std::array<int,N> group{};
    explicit GroupInteraction(const std::vector<std::vector<int>>& parts){
        if(parts.size()!=4)throw std::logic_error("four groups required");
        group.fill(-1);
        for(int g=0;g<4;++g)for(int t:parts[g]){
            if(t<0||t>=BLANK||group[t]!=-1)throw std::logic_error("group partition");
            group[t]=g;
        }
        for(int t=0;t<BLANK;++t)if(group[t]<0)throw std::logic_error("missing tile");
    }
    // Directed cross-group goal-slot occupancy and blank access.
    // These are rank features only, not admissible lower bounds.
    std::array<int,3> features(const Board& b) const{
        int flow[4][4]{},active[4]{},access[4]{9,9,9,9};
        int z=blank(b),cross=0,reciprocal=0,approach=0;
        for(int p=0;p<N;++p){
            int t=b[p];if(t==BLANK)continue;
            int g=group[t];
            if(p!=BLANK&&group[p]!=g){++flow[g][group[p]];++cross;}
            if(t==p)continue;
            ++active[g];
            for(int q:chain_adj[p])if(q>=0&&(chain_down[t][p]&(1u<<q)))
                access[g]=std::min(access[g],md(z,q));
        }
        for(int g=0;g<4;++g){
            for(int j=g+1;j<4;++j)reciprocal+=std::min(flow[g][j],flow[j][g]);
            if(active[g])approach+=access[g];
        }
        return {cross,reciprocal,approach};
    }
    double penalty(const Board& b,unsigned mode)const{
        auto f=features(b);
        return mode==1?.15*f[0]+.15*f[1]:.15*f[2];
    }
};
}
