#pragma once
#include "../neighbors/edge.hpp"
namespace p24 {
// Same 40 pairs, plus 30 two-square lines and 32 diagonals.
// File follows the Python ordering, by the two source positions.
struct Second: FastEdge {
    int16_t table[62][676];
    explicit Second(const char* file="research/cross/second.txt"):FastEdge(EdgeRank(file)){
        std::ifstream in(file);
        int tmp;
        for(int i=0;i<10627+40*676;i++)in>>tmp;
        for(auto& row:table)for(auto& v:row){
            if(!(in>>tmp))throw std::runtime_error("bad second pair");
            v=small(tmp);
        }
    }
    static constexpr auto ends(){
        std::array<std::pair<int,int>,62> pairs{};
        int k=0;
        for(int i=0;i<25;i++)for(int j=i+1;j<25;j++)
            if((j/5-i/5)+(i%5>j%5?i%5-j%5:j%5-i%5)==2)pairs[k++]={i,j};
        return pairs;
    }
    inline int extra(const Board& b)const{
        static constexpr auto pairs=ends();
        int s=0;
        #pragma GCC unroll 62
        for(int k=0;k<62;k++){
            const auto [i,j]=pairs[k];
            s+=table[k][26*b[i]+b[j]];
        }
        return s;
    }
    inline int operator()(Board b,int z,int m,int n)const{
        Board dual;
        uint8_t a[25],d[25];
        int v=high*std::max(m,n)+low*std::min(m,n)-cost[z][b[z]].value;
        #pragma GCC unroll 25
        for(int i=0;i<25;i++){
            int t=b[i];dual[t]=i;
            auto r=cost[i][t];v+=r.value;a[i]=r.f;d[t]=r.r;
        }
        a[z]=d[b[z]]=9;dual[b[z]]=25;b[z]=25;
        return v+blocks(a)+blocks(d)+edges(b)+edges(dual)+extra(b)+extra(dual);
    }
};
}
namespace p24 {
// Blend the second-neighbor estimator with the original ordinary-diversion score.
inline Second soften(const Second& a,const FastEdge& b,int ratio){
    Second x=a;
    auto m=[ratio](int u,int v){return u*ratio+v;};
    x.high=m(a.high,b.high);x.low=m(a.low,b.low);
    for(int i=0;i<25;i++)for(int t=0;t<25;t++)x.cost[i][t].value=FastEdge::small(m(a.cost[i][t].value,b.cost[i][t].value));
    for(int i=0;i<10000;i++)x.sq[i]=FastEdge::small(m(a.sq[i],b.sq[i]));
    for(int i=0;i<40;i++)for(int j=0;j<676;j++)x.pair[i][j]=FastEdge::small(m(a.pair[i][j],b.pair[i][j]));
    for(auto& row:x.table)for(auto& v:row)v=FastEdge::small(v*ratio);
    return x;
}
}
