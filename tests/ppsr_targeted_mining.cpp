#include "targeted_sequence_repair.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
using namespace p24;
using namespace p24::srs;
int main(int argc,char** argv){try{
    if(argc!=4)throw std::invalid_argument("plan shard shards");
    std::ifstream f(argv[1]);if(!f)throw std::runtime_error("plan");
    int shard=std::stoi(argv[2]),shards=std::stoi(argv[3]),row=0;
    std::cout<<"suite,seed_mode,case,known_optimal,seed_length,length,windows,nodes,capped,seconds,z,lo,lhs,rhs,path,board\n";
    std::string line;while(std::getline(f,line)){
        std::istringstream in(line);std::string suite,mode,seed;int id,d;Board b{};
        if(!(in>>suite>>mode>>id>>d>>seed))throw std::logic_error("plan row");
        if(suite=="deepcubea496")continue;
        if(row++%shards!=shard)continue;
        for(auto& t:b){int v;if(!(in>>v)||v<0||v>=N)throw std::logic_error("tile");t=uint8_t(v);}
        if(!replay(b,seed))throw std::logic_error("seed");
        auto start=Clock::now(),end=start+std::chrono::milliseconds(500);
        TargetStats st;SearchMemo memo;
        std::string p=seed,lhs,rhs;int root=-1,lo=-1;
        if(d<0||int(seed.size())>d){
            auto fwd=spine(b,seed);
            auto ws=windows(fwd,fwd,60,true,24);
            // Tight lower-bound slack and short windows first, then wider
            // node caps. No test-corpus words used in mining.
            std::stable_sort(ws.begin(),ws.end(),[](auto a,auto b){
                if(a.slack!=b.slack)return a.slack<b.slack;
                if(a.hi-a.lo!=b.hi-b.lo)return a.hi-a.lo<b.hi-b.lo;
                return a.lo<b.lo;
            });
            for(uint64_t cap:{4000ULL,30000ULL,180000ULL}){
                for(auto w:ws){
                    if(Clock::now()>=end)break;
                    ++st.windows;
                    auto alt=targeted(fwd[w.lo],fwd[w.hi],int(w.hi-w.lo)-2,std::nullopt,end,st,cap,true,false,&memo);
                    if(!alt)continue;
                    lhs=seed.substr(w.lo,w.hi-w.lo);rhs=*alt;root=blank(fwd[w.lo]);lo=int(w.lo);
                    p.replace(w.lo,w.hi-w.lo,rhs);
                    if(!replay(b,p)||p.size()+2!=seed.size()||(d>=0&&int(p.size())<d))throw std::logic_error("mined path");
                    break;
                }
                if(root>=0||Clock::now()>=end)break;
            }
        }
        std::cout<<suite<<','<<mode<<','<<id<<','<<d<<','<<seed.size()<<','<<p.size()<<','<<st.windows<<','<<st.nodes<<','<<st.capped<<','<<std::setprecision(9)<<std::chrono::duration<double>(Clock::now()-start).count()<<','<<root<<','<<lo<<','<<lhs<<','<<rhs<<','<<p<<','<<board_text(b)<<'\n';
    }return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
