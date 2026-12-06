#pragma once
#include "puzzle.hpp"
#include <chrono>
#include <iostream>
#include <random>

namespace p24 {
// These functions accept six distinct positions in [0,24] packed in the
// existing lexicographic rank order. The archive layout does not change.
inline uint32_t rank6_fixed(U64 id){
    unsigned a=(id>>25)&31,b=(id>>20)&31,c=(id>>15)&31;
    unsigned d=(id>>10)&31,e=(id>>5)&31,f=id&31;
    uint32_t used=(1u<<a)|(1u<<b);
    uint32_t r=(a*24+b-(a<b))*23+c-std::popcount(used&((1u<<c)-1));
    used|=1u<<c;r=r*22+d-std::popcount(used&((1u<<d)-1));
    used|=1u<<d;r=r*21+e-std::popcount(used&((1u<<e)-1));
    used|=1u<<e;return r*20+f-std::popcount(used&((1u<<f)-1));
}
struct RankTriple{uint32_t mask,prefix,suffix;};
inline const auto& rank_triples(){
    static const auto table=[](){
        std::array<RankTriple,32768> t{};
        for(unsigned i=0;i<t.size();++i){
            unsigned a=i>>10,b=(i>>5)&31,c=i&31;
            if(a>=25||b>=25||c>=25||a==b||a==c||b==c)continue;
            t[i]={(1u<<a)|(1u<<b)|(1u<<c),
                ((a*24+b-(a<b))*23+c-(a<c)-(b<c))*9240,
                ((a*21+b-(a<b))*20+c-(a<c)-(b<c))};
        }return t;
    }();return table;
}
inline uint32_t rank6_split(U64 id){
    const auto& table=rank_triples();const auto a=table[id>>15];
    unsigned q=id&32767,d=q>>10,e=(q>>5)&31,f=q&31;
    return a.prefix+table[q].suffix
        -420*std::popcount(a.mask&((1u<<d)-1))
        -20*std::popcount(a.mask&((1u<<e)-1))
        -std::popcount(a.mask&((1u<<f)-1));
}
inline uint32_t rank_selected(U64 id,int k,int mode){
    if(k==6){if(mode==1)return rank6_fixed(id);if(mode==2)return rank6_split(id);}
    return rank(id,k);
}
// Enumerate all valid six-position tuples in independent lexicographic order.
inline void rank_check(){
    uint32_t expected=0;
    auto visit=[&](auto&& self,int depth,U64 id,uint32_t used)->void{
        if(depth==6){
            if(rank(id,6)!=expected||rank6_fixed(id)!=expected||rank6_split(id)!=expected)
                throw std::logic_error("rank6 exhaustive mismatch");
            ++expected;return;
        }
        for(unsigned p=0;p<25;++p)if(!(used&(1u<<p)))self(self,depth+1,(id<<5)|p,used|(1u<<p));
    };
    visit(visit,0,0,0);
    if(expected!=entries(6))throw std::logic_error("rank6 coverage mismatch");
    std::cout<<"PASS rank6 exhaustive permutations="<<expected<<'\n';
}
inline void rank_bench(int count,uint64_t seed){
    if(count<1||count>10000000)throw std::invalid_argument("rank count must be 1..10000000");
    std::vector<U64> ids;ids.reserve(count);std::mt19937 rng(static_cast<uint32_t>(seed));
    for(int i=0;i<count;++i){U64 id=0;uint32_t used=0;
        for(int j=0;j<6;++j){unsigned p;do{p=rng()%25;}while(used&(1u<<p));used|=1u<<p;id=(id<<5)|p;}
        ids.push_back(id);
    }
    for(auto id:ids)if(rank(id,6)!=rank6_fixed(id)||rank(id,6)!=rank6_split(id))throw std::logic_error("rank6 sample mismatch");
    std::cout<<"mode,queries,repeat,seconds,checksum\n";
    for(int rep=0;rep<3;++rep){
        auto run=[&](const char* name,auto fn){uint64_t sum=0;auto t=std::chrono::steady_clock::now();
            for(auto id:ids)sum+=fn(id);
            std::cout<<name<<','<<count<<','<<rep<<','<<std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()<<','<<sum<<'\n';};
        run("reference",[](U64 id){return rank(id,6);});run("fixed",rank6_fixed);run("split",rank6_split);
    }
}
}
