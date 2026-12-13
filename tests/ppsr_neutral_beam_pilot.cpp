#include "ppsr_neutral_beam.hpp"
#include <iostream>
#include <iomanip>
using namespace p24;using namespace p24::ppsr;
int main(int argc,char** argv){try{
    if(argc!=8)throw std::invalid_argument("strict equal overlap long plan shard shards");
    LongTrie direct,longer;direct.strict_file(argv[1]);longer.strict_file(argv[1]);
    longer.word_file(argv[3]);longer.word_file(argv[4]);
    NeutralTrie neutral(argv[2]);
    std::cerr<<"PASS verified strict "<<direct.size()<<" long "<<longer.size()<<" directed neutral "<<neutral.size()<<'\n';
    // Audit that at least one loaded equality can be traversed both ways.
    std::ifstream e(argv[2]);int z;std::string a,r;if(!(e>>z>>a>>r))throw std::logic_error("audit rule");
    Board root=goal();std::swap(root[z],root[BLANK]);bool forward=false,reverse=false;
    auto deadline=NeutralClock::now()+std::chrono::seconds(1);
    neutral.neighbors(root,a,deadline,[&](std::string q){forward|=q==r;return true;});
    neutral.neighbors(root,r,deadline,[&](std::string q){reverse|=q==a;return true;});
    if(!forward||!reverse)throw std::logic_error("neutral bidirectional audit");
    std::ifstream f(argv[5]);if(!f)throw std::runtime_error("plan");
    int shard=std::stoi(argv[6]),shards=std::stoi(argv[7]),row=0;
    std::cout<<"suite,seed_mode,case,known_optimal,mode,budget_ms,seed_length,length,expanded,generated,duplicate,unique,discarded,depth,strict_calls,seconds,path,board\n";
    std::string line;while(std::getline(f,line)){
        if(row++%shards!=shard)continue;
        std::istringstream in(line);std::string suite,source,seed;int id,d;Board b{};
        if(!(in>>suite>>source>>id>>d>>seed))throw std::logic_error("plan");
        for(auto& t:b){int v;if(!(in>>v)||v<0||v>=N)throw std::logic_error("board");t=uint8_t(v);}
        if(!replay(b,seed))throw std::logic_error("seed");
        for(int ms:{1,5,50})for(int i=0;i<5;++i){
            int m=(i+row)%5;
            auto start=NeutralClock::now();NeutralStats st;
            auto p=neutral_search(b,seed,m>=3?longer:direct,(m==1||m==2||m==4)?&neutral:nullptr,m>=3?30:14,m==1?1:m==2||m==4?8:0,32,start+std::chrono::milliseconds(ms),st);
            double sec=std::chrono::duration<double>(NeutralClock::now()-start).count();
            if(p.size()>seed.size()||(seed.size()-p.size())%2||(d>=0&&int(p.size())<d)||!replay(b,p))throw std::logic_error("result");
            std::cout<<suite<<','<<source<<','<<id<<','<<d<<','<<std::array<const char*,5>{"direct","one","beam","overlap","beamlong"}[m]<<','<<ms<<','<<seed.size()<<','<<p.size()<<','<<st.expanded<<','<<st.generated<<','<<st.duplicate<<','<<st.unique<<','<<st.discarded<<','<<st.depth<<','<<st.strict_calls<<','<<std::setprecision(9)<<sec<<','<<p<<',';
            for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(b[i]);std::cout<<'\n';
        }
    }return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
