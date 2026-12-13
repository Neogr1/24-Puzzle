#include "ppsr.hpp"
#include <chrono>
#include <iostream>
#include <iomanip>
using namespace p24;
using namespace p24::ppsr;
int main(int argc,char** argv){try{
    if(argc!=3)throw std::invalid_argument("usage: ppsr_pilot RULES PLAN");
    Dictionary dict(argv[1]);std::cerr<<"PASS "<<dict.size()<<" exact permutation rules\n";
    std::ifstream f(argv[2]);if(!f)throw std::runtime_error("plan");
    std::cout<<"suite,seed_mode,case,known_optimal,mode,seed_length,length,applied,probes,seconds,path,board\n";
    std::string line;while(std::getline(f,line)){
        std::istringstream in(line);std::string suite,mode,seed;int id,d;Board b{};
        if(!(in>>suite>>mode>>id>>d>>seed))throw std::logic_error("plan row");
        for(auto& t:b){int v;if(!(in>>v)||v<0||v>=N)throw std::logic_error("tile");t=uint8_t(v);}
        if(!solvable(b)||!replay(b,seed))throw std::logic_error("seed");
        for(unsigned limit:{10u,12u,14u}){
            Stats st;auto begin=std::chrono::steady_clock::now();auto p=dict.rewrite(b,seed,limit,st);
            double sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
            if(p.size()>seed.size()||seed.size()-p.size()!=st.gain||(d>=0&&int(p.size())<d))throw std::logic_error("rewrite accounting");
            std::cout<<suite<<','<<mode<<','<<id<<','<<d<<",ppsr"<<limit<<','<<seed.size()<<','<<p.size()<<','<<st.applied<<','<<st.probes<<','<<std::setprecision(9)<<sec<<','<<p<<',';
            for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(b[i]);std::cout<<'\n';
        }
    }return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
