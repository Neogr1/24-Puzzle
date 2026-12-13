#include "sequence_pair_repair.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
using namespace p24;
using namespace p24::srs;
void audit(){
    const auto b=goal();const std::string seed="LURDLURDLURD",alt="ULDR";
    if(!replay(b,seed))throw std::logic_error("test seed");
    std::vector<Board> states{b};for(char m:seed){auto c=states.back();if(!apply_walk(c,std::string(1,m)))throw std::logic_error("step");states.push_back(c);}
    for(size_t i:{0u,4u,8u})for(size_t j:{0u,4u,8u})if(i<j){
        auto a=states[i],c=states[j];if(!apply_walk(a,alt)||!apply_walk(c,alt))throw std::logic_error("alt");
        auto x=delta_perm(states[i+4],a),y=delta_perm(states[j+4],c),both=b;
        auto p=combine(seed,{i,i+4,alt},{j,j+4,alt});
        if(!apply_walk(both,p))throw std::logic_error("combine");
        for(int k=0;k<N;++k)if(both[k]!=x[y[k]])throw std::logic_error("composition audit");
    }
    PairStats st;auto p=pair_shorten(b,"LR",6,Clock::now()+std::chrono::seconds(1),st);
    if(!p.empty()||!replay(b,p))throw std::logic_error("detour audit");
    std::cout<<"PASS disjoint permutation composition and direct shortening audit\n";
}
int main(int argc,char**argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=4)throw std::logic_error("usage: pair_pilot INPUT SHARD SHARDS");
    int shard=std::stoi(argv[2]),shards=std::stoi(argv[3]);if(shards<=0||shard<0||shard>=shards)throw std::logic_error("shard");
    std::ifstream f(argv[1]);if(!f)throw std::logic_error("input");
    std::cout<<"suite,seed_mode,case,known_optimal,mode,seed_length,length,visits,neutral,shorter,matches,overlap,completed,seconds,path,board\n";
    std::string line;int row=0;
    while(std::getline(f,line)){
        if(row++%shards!=shard)continue;
        std::istringstream in(line);std::string suite,source,seed;int id,d;Board b{};
        if(!(in>>suite>>source>>id>>d>>seed))throw std::logic_error("row");
        for(auto& t:b){int v;if(!(in>>v)||v<0||v>=N)throw std::logic_error("tile");t=uint8_t(v);}
        if(!solvable(b)||!replay(b,seed))throw std::logic_error("seed");
        for(int i=0;i<2;++i){
            unsigned width=(i+row)%2?12:10;PairStats st;auto start=Clock::now();
            auto p=pair_shorten(b,seed,width,start+std::chrono::milliseconds(500),st);
            double sec=std::chrono::duration<double>(Clock::now()-start).count();
            if(!replay(b,p)||(p.size()!=seed.size()&&p.size()+2!=seed.size())||(d>=0&&int(p.size())<d))throw std::logic_error("result");
            std::cout<<suite<<','<<source<<','<<id<<','<<d<<",pair"<<width<<','<<seed.size()<<','<<p.size()<<','<<st.visits<<','<<st.neutral<<','<<st.shorter<<','<<st.matches<<','<<st.overlap<<','<<st.completed<<','<<std::setprecision(9)<<sec<<','<<p<<',';
            for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(b[i]);std::cout<<'\n';
        }
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
