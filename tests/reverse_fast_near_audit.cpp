#include "reverse_fast_near.hpp"
#include <chrono>
#include <iostream>
#include <unordered_map>
using namespace p24;
using Clock=std::chrono::steady_clock;
int main(int argc,char** argv){try{
    if(argc!=2)throw std::invalid_argument("DB");
    Pdb p("6666",argv[1],true,true,false,0,true);
    reverse_residual::Evaluator ref(p);reverse_residual::FastNear fast(p);
    std::vector<Board> q{goal()};std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    for(size_t i=0;i<q.size();++i){auto b=q[i];int d=seen.at(pack(b));if(d>=10)continue;int z=blank(b);
        for(int m=0;m<4;++m){int j=neighbor(z,m);if(j<0)continue;auto a=b;std::swap(a[z],a[j]);if(seen.emplace(pack(a),d+1).second)q.push_back(a);}}
    size_t shallow=q.size();
    uint32_t state=0x981def35;auto rand=[&](){state^=state<<13;state^=state>>17;state^=state<<5;return state;};
    for(int i=0;i<10000;++i){auto b=goal();for(int j=24;j>0;--j)std::swap(b[j],b[rand()%(j+1)]);if(!solvable(b))std::swap(*std::find(b.begin(),b.end(),0),*std::find(b.begin(),b.end(),1));q.push_back(b);}
    uint64_t checks=0;for(auto b:q){
        auto base=ref.eval(b,false);for(int t:{INT_MAX,base.base+2,base.base+4}){
            auto a=ref.eval(b,false,nullptr,t),c=fast.eval(b,t);
            if(a.base!=c.base||a.group!=c.group||a.scalar!=c.scalar||a.disjoint!=c.disjoint||a.fractional!=c.fractional||a.lookups!=c.lookups)
                throw std::logic_error("fast cover mismatch");++checks;
        }
    }
    std::cout<<"PASS "<<checks<<" fast/reference exact field comparisons ("<<shallow<<" shallow, 10000 random)\n";
    uint64_t ns_ref=0,ns_fast=0,checksum=0;
    for(int rep=0;rep<4;++rep)for(size_t i=shallow;i<q.size();++i){
        auto b=q[i];int t=ref.eval(b,false).base+2;
        auto measure=[&](bool f){auto start=Clock::now();auto v=f?fast.eval(b,t):ref.eval(b,false,nullptr,t);
            auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();checksum+=v.fractional;
            (f?ns_fast:ns_ref)+=ns;};
        measure((i+rep)%2);measure(!((i+rep)%2));
    }
    std::cout<<"FAST_AUDIT mean_ref_ns="<<double(ns_ref)/40000<<" mean_fast_ns="<<double(ns_fast)/40000<<" checksum="<<checksum<<"\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
