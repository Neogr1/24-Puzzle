#pragma once
#include "puzzle.hpp"
#include <fstream>
namespace p24 {
struct LocalRank{
    int high,low,bonus=0;
    int tile[25][25],sq[10000];
    unsigned char code[25][25];
    explicit LocalRank(const char* file="research/rank/weights.txt"){
        std::ifstream in(file);
        in>>high>>low;
        auto sign=[](int x){return (x>0)-(x<0);};
        for(int p=0;p<25;p++)for(int t=0;t<25;t++){
            in>>tile[p][t];
            code[p][t]=4+sign(t%5-p%5)+3*sign(t/5-p/5);
        }
        for(auto& k:sq)in>>k;
        if(!in)throw std::runtime_error("bad rank weights");
    }
    int blocks(const unsigned char* c)const{
        int sum=0;
        for(int p=0;p<20;p+=5)for(int j=p;j<p+4;j++)
            sum+=sq[c[j]+10*c[j+1]+100*c[j+5]+1000*c[j+6]];
        return sum;
    }
    inline int operator()(const Board& b,int z,int m,int n)const{
        unsigned char a[25],d[25];
        int v=(high+bonus)*std::max(m,n)+low*std::min(m,n)-tile[z][b[z]];
        for(int p=0;p<25;p++){
            int t=b[p];v+=tile[p][t];
            a[p]=code[p][t];d[t]=8-a[p];
        }
        a[z]=d[b[z]]=9;
        return v+blocks(a)+blocks(d);
    }
};
}
