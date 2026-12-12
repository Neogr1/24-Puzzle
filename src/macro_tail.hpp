#pragma once
#include "puzzle.hpp"
#include <chrono>
namespace p24 {
// Bounded legal move sequence search. One uphill action consumes two extra
// moves relative to MD. Failed or interrupted probes never certify a bound.
inline bool macro_tail_dfs(Board& b,int z,int md_left,int steps,int prev,
                           unsigned& work,unsigned cap,std::string& path,
                           std::chrono::steady_clock::time_point deadline){
    if(md_left==0)return b==goal();
    if(steps<md_left||work>=cap)return false;
    if((work&31u)==0&&std::chrono::steady_clock::now()>=deadline)return false;
    ++work;
    for(int delta:{-1,1}){
        if(delta==1&&steps<md_left+2)continue;
        for(int m=0;m<4;++m){
            if(prev>=0&&m==(prev^1))continue;
            int q=neighbor(z,m);if(q<0)continue;
            int t=b[q];if(md(t,z)-md(t,q)!=delta)continue;
            std::swap(b[z],b[q]);path+=LABEL[m];
            bool ok=macro_tail_dfs(b,q,md_left+delta,steps-1,m,work,cap,path,deadline);
            std::swap(b[z],b[q]);
            if(ok)return true;
            path.pop_back();
            if(work>=cap)return false;
        }
    }
    return false;
}
inline bool macro_tail(const Board& b,int remaining_h,int max_length,unsigned uphill,
                       unsigned cap,unsigned& work,std::string& path,
                       std::chrono::steady_clock::time_point deadline){
    const int m=manhattan(b);
    path.clear();work=0;
    auto c=b;
    for(int bound=m;bound<=m+int(2*uphill)&&bound<=max_length;bound+=2){
        if(bound<remaining_h)continue;
        if(macro_tail_dfs(c,blank(b),m,bound,-1,work,cap,path,deadline))return true;
        if(work>=cap||std::chrono::steady_clock::now()>=deadline)break;
    }
    return false;
}
}
