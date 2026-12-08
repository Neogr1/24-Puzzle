#include "pdb.hpp"
#include "bounded_lookahead.hpp"
#include "threshold_lookahead.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <sstream>
#include <unordered_map>
using namespace p24;
using Clock=std::chrono::steady_clock;
using Cases=std::vector<std::pair<Board,int>>;
Cases read_cases(const char* path,size_t n){
    std::ifstream in(path);if(!in)throw std::runtime_error("missing corpus");std::string l;Cases a;
    while(std::getline(in,l)){if(l.empty()||l[0]=='#')continue;std::istringstream row(l);int id,d;Board b{};
        if(!(row>>id>>d))throw std::logic_error("bad corpus");
        for(auto& t:b){int x;if(!(row>>x)||x<0||x>=25)throw std::logic_error("bad tile");t=x;}
        if(!solvable(b))throw std::logic_error("bad parity");
        a.emplace_back(b,d);}
    if(a.size()!=n)throw std::logic_error("corpus coverage");
    return a;
}
int main(int argc,char**argv){try{
    if(argc!=4)throw std::invalid_argument("usage: lookahead_pdb DB KORF UNIFORM");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,true);h.fast_lines=true;
    Cases exact{{goal(),0}};std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    for(size_t i=0;i<exact.size();++i){auto [b,d]=exact[i];if(d==12)continue;int z=blank(b);for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;auto c=b;std::swap(c[z],c[q]);if(seen.emplace(pack(c),d+1).second)exact.emplace_back(c,d+1);}}
    if(exact.size()!=42272)throw std::logic_error("exact coverage");
    auto korf=read_cases(argv[2],50),uniform=read_cases(argv[3],100);
    Cases random;std::mt19937 rng(241208);for(int i=0;i<10000;++i){auto b=goal();std::shuffle(b.begin(),b.end(),rng);if(!solvable(b))std::swap(*std::find(b.begin(),b.end(),0),*std::find(b.begin(),b.end(),1));if(!solvable(b))throw std::logic_error("random parity");random.emplace_back(b,-1);}
    std::cout<<"cohort,n,depth,gap,proved,full_calls,threshold_calls,full_seconds,threshold_seconds\n";
    for(auto [name,cases]:{std::pair{"exact12",&exact},std::pair{"korf50",&korf},std::pair{"own_uniform100",&uniform},std::pair{"uniform10000",&random}}){
        std::vector<int> base;for(auto& [b,d]:*cases)base.push_back(h(b));
        for(int depth:{2,4})for(int gap:{2,4}){
            uint64_t full=0,shortcalls=0,proved=0;std::vector<bool> expected;size_t i=0;auto t=Clock::now();
            for(auto [b,d]:*cases){auto a=p24look::bounds(b,blank(b),-1,depth,h,full);if(a[0]!=base[i]||(d>=0&&a[depth]>d))throw std::logic_error("full bound");expected.push_back(a[depth]>=base[i++]+gap);}
            double full_s=std::chrono::duration<double>(Clock::now()-t).count();i=0;t=Clock::now();
            for(auto [b,d]:*cases){auto original=b;int target=base[i]+gap;bool v=p24look::threshold(b,blank(b),-1,depth,target,base[i],h,shortcalls);if(b!=original||v!=expected[i++]||(v&&d>=0&&target>d))throw std::logic_error("threshold mismatch");proved+=v;}
            std::cout<<name<<','<<cases->size()<<','<<depth<<','<<gap<<','<<proved<<','<<full<<','<<shortcalls<<','<<full_s<<','<<std::chrono::duration<double>(Clock::now()-t).count()<<'\n';
        }
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
