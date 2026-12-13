#include "ppsr_overlap.hpp"
#include <chrono>
#include <iomanip>
#include <iostream>
using namespace p24;
using namespace p24::ppsr;
int main(int argc,char** argv){try{
    if(argc!=5)throw std::invalid_argument("strict equal overlap plan");
    LongTrie base,combined,eq;
    for(auto* d:{&base,&combined,&eq})d->strict_file(argv[1]);
    combined.word_file(argv[3]);eq.word_file(argv[2]);eq.word_file(argv[3]);
    std::cerr<<"PASS exact dictionaries "<<base.size()<<' '<<combined.size()<<' '<<eq.size()<<'\n';
    std::ifstream f(argv[4]);if(!f)throw std::runtime_error("plan");
    std::cout<<"suite,seed_mode,case,known_optimal,mode,seed_length,length,applied,equal,probes,seconds,path,board\n";
    std::string line;while(std::getline(f,line)){
        std::istringstream in(line);std::string suite,mode,seed;int id,d;Board b{};
        if(!(in>>suite>>mode>>id>>d>>seed))throw std::logic_error("plan");
        for(auto& t:b){int v;if(!(in>>v)||v<0||v>=N)throw std::logic_error("board");t=uint8_t(v);}
        for(int k=0;k<3;++k){
            auto& dict=k==0?base:k==1?combined:eq;LongStats st;auto begin=std::chrono::steady_clock::now();
            auto p=dict.rewrite(b,seed,k==0?14:30,k==2,st);
            auto sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
            if(seed.size()-p.size()!=st.gain||(d>=0&&int(p.size())<d))throw std::logic_error("length");
            std::cout<<suite<<','<<mode<<','<<id<<','<<d<<','<<(k==0?"strict14":k==1?"overlap30":"equal30")<<','<<seed.size()<<','<<p.size()<<','<<st.strict<<','<<st.equal<<','<<st.probes<<','<<std::setprecision(9)<<sec<<','<<p<<',';
            for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(b[i]);std::cout<<'\n';
        }
    }return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
