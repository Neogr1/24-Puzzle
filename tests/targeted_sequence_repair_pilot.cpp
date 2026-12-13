#include "targeted_sequence_repair.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
using namespace p24;using namespace p24::srs;
void audit(){
    auto g=goal(),b=g;if(!apply_walk(b,"LU"))throw std::logic_error("audit seed");
    TargetStats s;auto end=Clock::now()+std::chrono::seconds(2);
    auto p=targeted(b,g,2,std::nullopt,end,s);if(!p||!replay(b,*p))throw std::logic_error("target audit");
    auto a=targeted(g,b,2,counts("LU"),end,s);auto c=g;if(!a||!apply_walk(c,*a)||c!=b)throw std::logic_error("counts audit");
    if(targeted(b,g,0,std::nullopt,end,s))throw std::logic_error("false hit");
    auto r=reverse_spine("DR");if(r.front()!=b)throw std::logic_error("reverse audit");
    TargetStats t,u;if(!subpath_exact(g,"LR",end,t).empty()||!residual_repair(g,"LR",end,u).empty())throw std::logic_error("detour audit");
    // Independent shallow exact distances for arbitrary (non-goal) target.
    std::vector<Board> q{b};std::vector<int> d{0};std::unordered_set<Key,Hash> seen{pack(b)};
    for(size_t i=0;i<q.size();++i){auto x=q[i];auto h=d[i];if(relative_lc(x,target_positions(b))>h)throw std::logic_error("relative bound");if(h==5)continue;
        for(int m=0;m<4;++m){auto y=x;int z=blank(y),j=neighbor(z,m);if(j<0)continue;std::swap(y[z],y[j]);if(seen.insert(pack(y)).second){q.push_back(y);d.push_back(h+1);}}
    }
    for(size_t i=0;i<q.size();++i){TargetStats x;auto p=targeted(q[i],b,d[i],std::nullopt,end,x);auto y=q[i];if(!p||!apply_walk(y,*p)||y!=b)throw std::logic_error("oracle");}
    std::mt19937_64 rng(42);uint64_t edges=0;
    for(int trial=0;trial<64;++trial){
        auto target=g,board=g;
        for(auto* v:{&target,&board})for(int k=0;k<64;++k){
            int z=blank(*v),m=int(rng()%4),j=neighbor(z,m);if(j>=0)std::swap((*v)[z],(*v)[j]);
        }
        auto pos=target_positions(target);
        for(int step=0;step<512;++step){
            int z=blank(board),h=relative_lc(board,pos);
            for(int m=0;m<4;++m){int j=neighbor(z,m);if(j<0)continue;
                auto child=board;int nh=relative_move(child,pos,z,j,h);
                if(nh!=relative_lc(child,pos))throw std::logic_error("incremental LC mismatch");
                int old=relative_move(child,pos,j,z,nh);
                if(old!=h||child!=board)throw std::logic_error("rollback mismatch");
                ++edges;
            }
            int j=neighbor(z,int(rng()%4));if(j>=0)std::swap(board[z],board[j]);
        }
    }
    end=Clock::now()+std::chrono::seconds(2);
    for(size_t i=0;i<q.size();++i){
        TargetStats x;auto a=targeted(q[i],b,d[i],std::nullopt,end,x);
        if(!a)throw std::logic_error("missing witness");
        for(bool constrained:{false,true}){
            auto cnt=constrained?std::optional<Counts>(counts(*a)):std::nullopt;
            TargetStats l,r;auto p=targeted(q[i],b,d[i],cnt,end,l,60000,false);
            auto z=targeted(q[i],b,d[i],cnt,end,r,60000,true);
            if(!p||p!=z||l.nodes!=r.nodes)throw std::logic_error("incremental search mismatch");
        }
    }
    std::cout<<"PASS incremental LC edges "<<edges<<"; arbitrary target BFS "<<q.size()<<" states; counts, reverse and detour audits\n";
}
int main(int argc,char** argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=4)throw std::logic_error("usage: target INPUT SHARD SHARDS");
    int shard=std::stoi(argv[2]),shards=std::stoi(argv[3]);if(shards<=0||shard<0||shard>=shards)throw std::logic_error("shard");
    std::ifstream f(argv[1]);if(!f)throw std::logic_error("input");
    std::cout<<"suite,seed_mode,case,known_optimal,mode,seed_length,length,deletes,legal,candidates,windows,nodes,capped,best_energy,residual,seconds,path,board\n";
    std::string line;int row=0;while(std::getline(f,line)){
        if(row++%shards!=shard)continue;
        std::istringstream in(line);std::string suite,source,seed;int id,d;Board b{};
        if(!(in>>suite>>source>>id>>d>>seed))throw std::logic_error("row");
        for(auto& t:b){int n;if(!(in>>n)||n<0||n>=N)throw std::logic_error("tile");t=uint8_t(n);}
        if(!solvable(b)||!replay(b,seed))throw std::logic_error("seed");
        for(int i=0;i<4;++i){int mode=(i+row)%4;bool residual=mode%2,incremental=mode>=2;TargetStats s;auto start=Clock::now(),end=start+std::chrono::milliseconds(500);
            auto p=residual?residual_repair(b,seed,end,s,incremental):subpath_exact(b,seed,end,s,incremental);
            if(!replay(b,p)||(p.size()!=seed.size()&&p.size()+2!=seed.size())||(d>=0&&int(p.size())<d))throw std::logic_error("result");
            std::cout<<suite<<','<<source<<','<<id<<','<<d<<','<<(incremental?(residual?"inc_residual":"inc_subpath"):(residual?"residual":"subpath"))<<','<<seed.size()<<','<<p.size()<<','<<s.deletes<<','<<s.legal<<','<<s.candidates<<','<<s.windows<<','<<s.nodes<<','<<s.capped<<','<<s.best_energy<<','<<s.residual<<','<<std::setprecision(9)<<std::chrono::duration<double>(Clock::now()-start).count()<<','<<p<<','<<board_text(b)<<'\n';
        }
    }return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
