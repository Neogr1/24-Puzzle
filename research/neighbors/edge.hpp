#pragma once
#include "../rank/local.hpp"
namespace p24 {
struct EdgeRank:LocalRank {
    int cost[40][26*26];
    EdgeRank(const char* file="research/neighbors/edges.txt"):LocalRank(file){
        std::ifstream in(file);
        int tmp;
        for(int i=0;i<10627;i++)in>>tmp;
        for(auto& row:cost)for(auto& w:row)in>>w;
        if(!in)throw std::runtime_error("bad edge weights");
    }
    int edges(const Board& x)const{
        int s=0,k=0;
        for(int p=0;p<25;++p){
            if(p%5!=4)s+=cost[k++][x[p]*26+x[p+1]];
            if(p<20)s+=cost[k++][x[p]*26+x[p+5]];
        }
        return s;
    }
    int operator()(Board b,int z,int m,int n)const{
        int v=LocalRank::operator()(b,z,m,n);
        Board dual; for(int i=0;i<25;i++)dual[b[i]]=i;
        dual[b[z]]=25;b[z]=25;
        return v+edges(b)+edges(dual);
    }
};
}

namespace p24 {
// Load tile terms together with both directions. Keep the adjacencies
// in signed 16-bit tables and evaluate the pair features by rows and columns.
struct FastEdge {
    int high,low;
    int16_t sq[10000];
    int16_t pair[40][676];
    static int16_t small(int v){
        if(v<-32768||v>32767)throw std::range_error("edge score");
        return int16_t(v);
    }
    struct Tile {int16_t value;uint8_t f,r;};
    Tile cost[25][25];
    explicit FastEdge(const EdgeRank& x){
        high=x.high;low=x.low;
        for(int i=0;i<10000;i++)sq[i]=small(x.sq[i]);
        for(int i=0;i<25;i++)for(int t=0;t<25;t++)
            cost[i][t]={small(x.tile[i][t]),x.code[i][t],uint8_t(8-x.code[i][t])};
        int k=0,h=0,v=20;
        for(int p=0;p<25;p++){
            auto set=[&](int j){
                for(int i=0;i<676;i++)pair[j][i]=small(x.cost[k][i]);
                ++k;
            };
            if(p%5!=4)set(h++);
            if(p<20)set(v++);
        }
    }
    inline int blocks(const uint8_t* a)const{
        int w[20];
        #pragma GCC unroll 5
        for(int i=0;i<5;i++){
            #pragma GCC unroll 4
            for(int j=0;j<4;j++)w[4*i+j]=a[5*i+j]+a[5*i+j+1]*10;
        }
        int s=0;
        #pragma GCC unroll 16
        for(int i=0;i<16;i++)s+=sq[w[i]+100*w[i+4]];
        return s;
    }
    inline int edges(const Board& b)const{
        int s=0;
        #pragma GCC unroll 5
        for(int i=0;i<5;i++){
            #pragma GCC unroll 4
            for(int j=0;j<4;j++)s+=pair[i*4+j][b[i*5+j]*26+b[i*5+j+1]];
        }
        #pragma GCC unroll 20
        for(int i=0;i<20;i++)s+=pair[20+i][b[i]*26+b[i+5]];
        return s;
    }
    inline int operator()(Board b,int z,int m,int n)const{
        Board dual;
        uint8_t a[25],d[25];
        int v=high*std::max(m,n)+low*std::min(m,n)-cost[z][b[z]].value;
        #pragma GCC unroll 25
        for(int i=0;i<25;i++){
            int t=b[i];
            dual[t]=i;
            auto r=cost[i][t];v+=r.value;a[i]=r.f;d[t]=r.r;
        }
        a[z]=d[b[z]]=9;
        dual[b[z]]=25;b[z]=25;
        return v+blocks(a)+blocks(d)+edges(b)+edges(dual);
    }
};
}

namespace p24 {
inline EdgeRank mix_edge(const EdgeRank& hard, const EdgeRank& ordinary, int weight){
    auto x=hard;
    auto mix=[&](int a,int b){return weight*a+b;};
    x.high=mix(hard.high,ordinary.high);x.low=mix(hard.low,ordinary.low);
    for(int i=0;i<25;i++)for(int j=0;j<25;j++)
        x.tile[i][j]=mix(hard.tile[i][j],ordinary.tile[i][j]);
    for(int i=0;i<10000;i++)x.sq[i]=mix(hard.sq[i],ordinary.sq[i]);
    for(int i=0;i<40;i++)for(int j=0;j<676;j++)
        x.cost[i][j]=mix(hard.cost[i][j],ordinary.cost[i][j]);
    return x;
}
}
