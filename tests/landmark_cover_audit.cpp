#include "landmark_cover.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <sstream>
#include <unordered_map>
using namespace p24;
using Clock=std::chrono::steady_clock;
using Cases=std::vector<std::pair<Board,int>>;
Cases read_cases(const char* p,size_t n){
    std::ifstream f(p);if(!f)throw std::runtime_error("missing corpus");std::string l;Cases v;
    while(std::getline(f,l)){if(l.empty()||l[0]=='#')continue;std::istringstream s(l);int id,d;Board b{};
        if(!(s>>id>>d))throw std::logic_error("bad case");
        for(auto& x:b){int a;if(!(s>>a)||a<0||a>=N)throw std::logic_error("bad tile");x=uint8_t(a);}
        if(!solvable(b))throw std::logic_error("bad board");
        v.emplace_back(b,d);
    }
    if(v.size()!=n)throw std::logic_error("coverage");
    return v;
}
int main(int argc,char** argv){try{
    if(argc!=4)throw std::invalid_argument("usage: landmark_cover_audit DB KORF UNIFORM");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    LandmarkCover lc(h.pdbs[0]);
    Cases exact{{goal(),0}};std::unordered_map<Key,size_t,Hash> seen{{pack(goal()),0}};
    for(size_t i=0;i<exact.size();++i){auto [b,d]=exact[i];if(d==12)continue;int z=blank(b);
        for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;auto a=b;std::swap(a[z],a[q]);if(seen.emplace(pack(a),exact.size()).second)exact.emplace_back(a,d+1);}
    }
    if(exact.size()!=42272)throw std::logic_error("exact coverage");
    auto korf=read_cases(argv[2],50),own=read_cases(argv[3],100);Cases random;std::mt19937 rng(241211);
    for(int i=0;i<10000;++i){auto b=goal();std::shuffle(b.begin(),b.end(),rng);if(!solvable(b))std::swap(*std::find(b.begin(),b.end(),0),*std::find(b.begin(),b.end(),1));if(!solvable(b))throw std::logic_error("random parity");random.emplace_back(b,-1);}
    std::cout<<"groups="<<lc.groups()<<" covers="<<lc.combinations()<<'\n';
    std::cout<<"suite,n,base_mean,fixed_mean,cover_mean,fixed_gains,cover_gains,cover_over_fixed,max_gain,base_seconds,cover_seconds,threshold_seconds,proofs,edges,reference_seconds,fast_seconds\n";
    for(auto [name,cases]:{std::pair{"exact12",&exact},std::pair{"korf50",&korf},std::pair{"own_uniform100",&own},std::pair{"uniform10000",&random}}){
        std::vector<int> base;auto t=Clock::now();long long sb=0,sf=0,sc=0;size_t fg=0,cg=0,cf=0,proofs=0,edges=0;int mx=0;
        for(auto& [b,d]:*cases){base.push_back(h(b));sb+=base.back();}
        double bt=std::chrono::duration<double>(Clock::now()-t).count();t=Clock::now();
        std::vector<LandmarkCover::Values> vals;vals.reserve(cases->size());
        for(auto& [b,d]:*cases)vals.push_back(lc.evaluate(b));
        double ct=std::chrono::duration<double>(Clock::now()-t).count();t=Clock::now();
        for(size_t i=0;i<cases->size();++i){auto [b,d]=(*cases)[i];auto v=vals[i];int a=base[i];
            if(v.individual[0]!=a||v.fixed<a||v.cover<v.fixed||(d>=0&&v.cover>d)||((v.cover-a)&1)||((v.fixed-a)&1))throw std::logic_error("bound violation");
            sf+=v.fixed;sc+=v.cover;fg+=v.fixed>a;cg+=v.cover>a;cf+=v.cover>v.fixed;mx=std::max(mx,v.cover-a);
            lc.verify_fast(b);bool p=lc.proves(b,a+2);if(p!=lc.proves_reference(b,a+2))throw std::logic_error("fast threshold mismatch");if(p!=(v.cover>=a+2))throw std::logic_error("threshold violation");proofs+=p;
        }
        double pt=std::chrono::duration<double>(Clock::now()-t).count();
        if(cases==&exact){for(size_t i=0;i<exact.size();++i){auto [b,d]=exact[i];int z=blank(b);for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;auto a=b;std::swap(a[z],a[q]);auto j=seen.find(pack(a));if(j==seen.end())continue;++edges;
            if(std::abs(vals[i].cover-vals[j->second].cover)>1||std::abs(vals[i].fixed-vals[j->second].fixed)>1)throw std::logic_error("consistency violation");}}}
        auto rt=Clock::now();size_t reference_count=0,fast_count=0;
        for(size_t i=0;i<cases->size();++i)reference_count+=lc.proves_reference((*cases)[i].first,base[i]+2);
        auto ft=Clock::now();
        for(size_t i=0;i<cases->size();++i)fast_count+=lc.proves((*cases)[i].first,base[i]+2);
        double fast_time=std::chrono::duration<double>(Clock::now()-ft).count(),reference_time=std::chrono::duration<double>(ft-rt).count();
        if(reference_count!=proofs||fast_count!=proofs)throw std::logic_error("timed proof count mismatch");
        double n=cases->size();std::cout<<name<<','<<cases->size()<<','<<sb/n<<','<<sf/n<<','<<sc/n<<','<<fg<<','<<cg<<','<<cf<<','<<mx<<','<<bt<<','<<ct<<','<<pt<<','<<proofs<<','<<edges<<','<<reference_time<<','<<fast_time<<'\n';
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
