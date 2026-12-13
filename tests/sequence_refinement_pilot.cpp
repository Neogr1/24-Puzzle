#include "sequence_refinement.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <unordered_map>
using namespace p24;
using namespace p24::srs;
void audit(){
    struct Item{Board b;std::string p;};
    std::vector<Item> q{{goal(),""}};std::unordered_map<Key,bool,Hash> seen{{pack(goal()),true}};
    std::mt19937_64 rng(42);unsigned checks=0;
    for(size_t i=0;i<q.size();++i){
        auto [b,p]=q[i];if(!replay(b,p)||!feasible(counts(p),directional_lower(b)))throw std::logic_error("direction bound audit");
        for(int k=0;k<8;++k){auto x=p;mutate(x,rng);if(counts(x)!=counts(p))throw std::logic_error("mutation counts");auto c=b;if(apply_walk(c,x)&&blank(c)!=BLANK)throw std::logic_error("mutation endpoint");++checks;}
        if(p.size()==9)continue;
        for(int m=0;m<4;++m){int z=blank(b),a=neighbor(z,m);if(a<0)continue;auto c=b;std::swap(c[z],c[a]);if(seen.emplace(pack(c),true).second)q.push_back({c,LABEL[m^1]+p});}
    }
    // Explicit detour with a removable opposite pair.
    Stats st;auto p=shorten(goal(),"LR",true,Clock::now()+std::chrono::seconds(1),42,st);
    if(!p.empty()||!replay(goal(),p))throw std::logic_error("shortening audit");
    std::cout<<"PASS "<<q.size()<<" exact BFS directional bounds, "<<checks<<" count-preserving mutations, removable detour\n";
}
int main(int argc,char**argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=4)throw std::logic_error("usage: sequence_pilot INPUT SHARD SHARDS");
    int shard=std::stoi(argv[2]),shards=std::stoi(argv[3]);if(shards<=0||shard<0||shard>=shards)throw std::logic_error("shard");
    std::ifstream f(argv[1]);if(!f)throw std::logic_error("input");
    std::cout<<"suite,seed_mode,case,known_optimal,mode,seed_length,target_length,length,lower_l,lower_r,lower_u,lower_d,feasible_axes,deletes,legal_deletes,attempts,legal,accepted,best_energy,seconds,path,board\n";
    std::string line;int row=0;
    while(std::getline(f,line)){
        if(row++%shards!=shard)continue;
        std::istringstream in(line);std::string suite,source,seed;int id,d;Board b{};
        if(!(in>>suite>>source>>id>>d>>seed))throw std::logic_error("row");
        for(auto& t:b){int v;if(!(in>>v)||v<0||v>=N)throw std::logic_error("tile");t=uint8_t(v);}
        if(!solvable(b)||!replay(b,seed))throw std::logic_error("seed replay");
        auto lb=directional_lower(b);auto cnt=counts(seed);if(!feasible(cnt,lb))throw std::logic_error("seed bound");
        for(int i=0;i<2;++i){
            bool sa=(i+row)%2;Stats st;auto start=Clock::now();
            auto p=shorten(b,seed,sa,start+std::chrono::milliseconds(500),Hash{}(pack(b))^0x24beef,st);
            double sec=std::chrono::duration<double>(Clock::now()-start).count();
            if(!replay(b,p)||(p.size()!=seed.size()&&p.size()+2!=seed.size())||(d>=0&&int(p.size())<d)||!feasible(counts(p),lb))throw std::logic_error("result");
            std::cout<<suite<<','<<source<<','<<id<<','<<d<<','<<(sa?"sa":"greedy")<<','<<seed.size()<<','<<int(seed.size())-2<<','<<p.size();
            for(int x:lb)std::cout<<','<<x;
            std::cout<<','<<st.feasible_axes<<','<<st.deletes<<','<<st.legal_deletes<<','<<st.attempts<<','<<st.legal<<','<<st.accepted<<','<<st.best_energy<<','<<std::setprecision(9)<<sec<<','<<p<<',';
            for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(b[i]);std::cout<<'\n';
        }
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
