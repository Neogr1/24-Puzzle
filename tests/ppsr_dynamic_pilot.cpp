#include "targeted_sequence_repair.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
using namespace p24;using namespace p24::srs;
std::string slack_repair(const Board& b,const std::string& seed,Clock::time_point end,TargetStats& st){
    SearchMemo memo;auto f=spine(b,seed);auto ws=windows(f,f,60,true,24);
    std::stable_sort(ws.begin(),ws.end(),[](auto a,auto b){
        if(a.slack!=b.slack)return a.slack<b.slack;
        if(a.hi-a.lo!=b.hi-b.lo)return a.hi-a.lo<b.hi-b.lo;
        return a.lo<b.lo;
    });
    for(uint64_t cap:{4000ULL,30000ULL,180000ULL}){
        for(auto w:ws){
            if(Clock::now()>=end)return seed;
            ++st.windows;auto alt=targeted(f[w.lo],f[w.hi],int(w.hi-w.lo)-2,std::nullopt,end,st,cap,true,false,&memo);
            if(alt){auto p=seed;p.replace(w.lo,w.hi-w.lo,*alt);
                if(p.size()+2!=seed.size()||!replay(b,p))throw std::logic_error("slack repair");return p;}
        }
    }return seed;
}
int main(int argc,char** argv){try{
    if(argc!=4)throw std::invalid_argument("plan shard shards");
    std::ifstream f(argv[1]);if(!f)throw std::runtime_error("plan");
    int shard=std::stoi(argv[2]),shards=std::stoi(argv[3]),row=0;
    std::cout<<"suite,seed_mode,case,known_optimal,mode,seed_length,length,windows,nodes,capped,seconds,path,board\n";
    std::string line;while(std::getline(f,line)){
        std::istringstream in(line);std::string suite,source,seed;int id,d;Board b{};
        if(!(in>>suite>>source>>id>>d>>seed))throw std::logic_error("plan row");
        if(suite!="deepcubea496")continue;
        if(row++%shards!=shard)continue;
        for(auto& t:b){int v;if(!(in>>v)||v<0||v>=N)throw std::logic_error("tile");t=uint8_t(v);}
        if(!replay(b,seed))throw std::logic_error("seed");
        for(int i=0;i<3;++i){
            int mode=(i+row)%3;auto start=Clock::now(),end=start+std::chrono::milliseconds(500);TargetStats st;
            std::string p;
            if(mode==0)p=repair_portfolio(b,seed,end,st);
            else if(mode==1)p=slack_repair(b,seed,end,st);
            else{
                p=slack_repair(b,seed,std::min(end,start+std::chrono::milliseconds(200)),st);
                if(Clock::now()<end)p=repair_portfolio(b,p,end,st);
            }
            if(p.size()>seed.size()||(seed.size()-p.size())%2||!replay(b,p)||(d>=0&&int(p.size())<d))throw std::logic_error("result");
            std::cout<<suite<<','<<source<<','<<id<<','<<d<<','<<std::array<const char*,3>{"portfolio","slack","hybrid"}[mode]<<','<<seed.size()<<','<<p.size()<<','<<st.windows<<','<<st.nodes<<','<<st.capped<<','<<std::setprecision(9)<<std::chrono::duration<double>(Clock::now()-start).count()<<','<<p<<','<<board_text(b)<<'\n';
        }
    }return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
