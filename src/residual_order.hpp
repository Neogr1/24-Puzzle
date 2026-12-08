#pragma once
#include "pdb.hpp"
#include "hard_rank_linear.hpp"
namespace p24 {
// Frozen ridge lambda=1, train-only fit, validation selection, artifact
// 16115384973 / run 47946488164. Order only; never use as a lower bound.
inline double residual_order_score(const Pdb& pdb,const Board& b,int h,unsigned model=0){
    if(model==2){int misplaced=0;for(int i=0;i<25;++i)misplaced+=b[i]!=i&&b[i]!=BLANK;return hard_rank_cheap(manhattan(b),line_conflict(b),h,misplaced,md(blank(b),BLANK));}
    if(model>2)throw std::invalid_argument("unknown residual rank model");
    Board pos{},tr{};int misplaced=0;
    for(int i=0;i<25;++i){int x=b[i];pos[x]=i;tr[transpose(x)]=transpose(i);misplaced+=x!=i&&x!=BLANK;}
    std::array<int,2> sums{};int mn=1000,mx=0,sum=0,nz=0;
    for(int s=0;s<2;++s){const auto& ps=s?tr:pos;
        for(size_t g=0;g<pdb.groups.size();++g){
            U64 id=0;int mdg=0;for(int t:pdb.groups[g]){id=(id<<5)|ps[t];mdg+=md(t,ps[t]);}
            int v=pdb.lookup(g,id,mdg,ps[BLANK]),r=v-mdg;
            sums[s]+=v;mn=std::min(mn,r);mx=std::max(mx,r);sum+=r;nz+=r!=0;
        }
    }
    int m=manhattan(b),lc=line_conflict(b);
    if(h!=std::max({lc,sums[0],sums[1]}))throw std::logic_error("ranking feature bound mismatch");
    const std::array<double,12> x{double(m),double(lc),double(h),double(std::min(sums[0],sums[1])),double(std::max(sums[0],sums[1])),double(std::abs(sums[0]-sums[1])),double(mn),double(mx),double(sum),double(nz),double(misplaced),double(md(pos[BLANK],BLANK))};
    if(model==1)return hard_rank_full(x);
    constexpr std::array<double,12> w{0.027823075121752038,0.029493348771995057,0.023321493167162671,0.024698930531771465,0.023310992895004073,0.014838917534867182,0.58023335757745786,0.015697018346790916,0.032247668778452837,0.16135000063286251,0.029112490847155791,-0.026723769720505934};
    double v=-1.6718019514762155;for(size_t i=0;i<x.size();++i)v+=x[i]*w[i];
    return std::max(0.,v);
}
}
