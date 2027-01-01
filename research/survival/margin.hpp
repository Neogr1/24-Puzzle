#pragma once
#include "access.hpp"

// The reference only enters observe(), after selection. Reconstructing
// the cutoff does not permute the layer or change tie breaking.
struct Margin : Watch {
    const Atlas& atlas;
    int weight;
    mutable int gap=0, pdb=0, tile=0, block=0, edge=0, access=0;

    static int pressure(const Board& b,int z){
        auto a=access_rank::measure(b,z);
        auto d=access_rank::measure(inverse(b),b[z]);
        return a.sum+d.sum+4*(a.peak+d.peak);
    }
    int operator()(const Board& b,int z,int a,int c)const{
        int score=base(b,z,a,c);
        return weight ? score+weight*pressure(b,z) : score;
    }
    void account(const State& x,int sign)const{
        Board b=x.b,dual=inverse(b);
        int z=x.z;
        Eval e(atlas,b,z);
        pdb+=sign*(base.high*e.bound()+base.low*std::min(e.sum[0],e.sum[1]));
        uint8_t f[N],r[N];
        for(int i=0;i<N;++i){
            auto v=base.cost[i][b[i]];
            if(i!=z)tile+=sign*v.value;
            f[i]=v.f;r[b[i]]=v.r;
        }
        f[z]=r[b[z]]=9;
        block+=sign*(base.blocks(f)+base.blocks(r));
        access+=sign*pressure(b,z);
        dual[b[z]]=25;b[z]=25;
        edge+=sign*(base.edges(b)+base.edges(dual));
    }
    template<class Node>
    void observe(const std::vector<Node>& v,int depth,bool flip,int side)const{
        if(lost)return;
        Watch::observe(v,depth,flip,side);
        if(!lost)return;
        if(v.size()!=8192)throw std::logic_error("loss without cutoff");
        const auto& last=*std::max_element(v.begin(),v.end(),[](const Node& a,const Node& b){
            return a.score!=b.score?a.score<b.score:a.hash<b.hash;
        });
        Eval e(atlas,target.b,target.z);
        gap=(*this)(target.b,target.z,e.sum[0],e.sum[1])-last.score;
        account(target,1);account(last,-1);
        if(gap<0||gap!=pdb+tile+block+edge+weight*access)
            throw std::logic_error("inconsistent cutoff");
    }
};
