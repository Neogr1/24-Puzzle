#include "access.hpp"
#include <iostream>
#include <random>
#include <queue>
#include <unordered_set>
using namespace access_rank;
Access scalar(const Board& b,int z){
    std::array<int,N> d{};
    d.fill(N);d[z]=0;
    for(int k=0;k<N;++k)for(int p=0;p<N;++p)for(int i=0;i<4;++i){
        int q=neighbor(p,i);
        if(q>=0)d[q]=std::min(d[q],d[p]+int(md(p,b[q])>md(q,b[q])));
    }
    Access a;
    for(int i=0;i<N;++i)if(i!=z&&i!=b[i]){
        a.blocked+=d[i]>0;a.sum+=d[i];a.peak=std::max(a.peak,d[i]);
    }
    return a;
}
int main(){
    std::mt19937 rng(9917);
    Board b=goal();
    for(int i=0;i<10000;++i){
        std::shuffle(b.begin(),b.end(),rng);
        if(measure(b,i%N)!=scalar(b,i%N))return 1;
    }
    std::queue<std::pair<Board,int>> q;
    std::unordered_set<Key,Hash> seen;
    q.push({goal(),0});seen.insert(pack(goal()));
    int improved=0;
    while(!q.empty()){
        auto [x,d]=q.front();q.pop();
        Board inv;
        for(int i=0;i<N;++i)inv[x[i]]=i;
        int z=blank(x);
        int price=std::max(measure(x,z).peak,measure(inv,BLANK).peak);
        if(manhattan(x)+2*price>d)return 2;
        improved+=price>0;
        if(d==12)continue;
        for(int m=0;m<4;++m){
            int p=neighbor(z,m);
            if(p<0)continue;
            Board y=x;std::swap(y[z],y[p]);
            if(seen.insert(pack(y)).second)q.push({y,d+1});
        }
    }
    std::cout<<"scalar 10000 BFS "<<seen.size()<<" stronger than MD "<<improved<<'\n';
    return seen.size()!=42272||improved==0;
}
