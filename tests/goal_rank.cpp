#include "search.hpp"
#include "root_bounded_dfs.hpp"
#include <unistd.h>
#include <sched.h>
#include <sys/wait.h>
#include <cerrno>
#include "backbeam5.hpp"
#include "join_layer.hpp"
#include <map>
#include "reverse_corner.hpp"
#include "edge_exhaustion.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <sys/resource.h>
using namespace p24;
struct Case{int id,known;Board b;};
std::vector<Case> read_cases(const char* file){
    std::ifstream f(file);if(!f)throw std::runtime_error("missing corpus");
    std::vector<Case> rows;std::string line;
    while(std::getline(f,line)){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream s(line);Case c{};int t;
        if(!(s>>c.id>>c.known))throw std::logic_error("bad case");
        for(auto& v:c.b){if(!(s>>t)||t<0||t>=N)throw std::logic_error("bad tile");v=t;}
        if(!solvable(c.b))throw std::logic_error("bad board");
        rows.push_back(c);
    }
    return rows;
}
using Time=Clock::time_point;
void pin_to(int cpu){
    cpu_set_t set;CPU_ZERO(&set);CPU_SET(cpu,&set);
    if(sched_setaffinity(0,sizeof(set),&set))throw std::runtime_error("affinity");
}
std::map<int,std::string> seeds(const char* file){
    std::ifstream f(file);std::map<int,std::string> result;
    std::string line;std::getline(f,line);
    while(std::getline(f,line)){
        std::istringstream stream(line);std::vector<std::string> a;
        for(std::string x;std::getline(stream,x,',');)a.push_back(x);
        if(a.at(4)=="join")result.emplace(std::stoi(a.at(0)),a.at(14));
    }
    return result;
}
void trial(const Case& c,const Heuristic& h,int cpu,int mode,int group,int shard,const std::string& seed){
    pin_to(cpu);
    const char* names[]={"plain","half","full","mix"};
    auto start=Clock::now(),end=start+std::chrono::seconds(60);
    auto elapsed=[&](){return std::chrono::duration<double>(Clock::now()-start).count();};
    const Board& b=c.b;
    BeamStats stats;
    auto path=seed;
    if(!replay(b,seed))throw std::logic_error("bad input");
        Board anchor=b;std::string shift;
        auto dist=[](int p){return std::min(p/5,4-p/5)+std::min(p%5,4-p%5);};
        while(!reverse_corner::corner(blank(anchor))){
            int z=blank(anchor),pick=-1;
            for(int m=0;m<4;m++){
                int q=neighbor(z,m);
                if(q<0||int(shift.size())+1+dist(q)>4)continue;
                if(pick<0||dist(q)<dist(neighbor(z,pick)))pick=m;
                if(LABEL[m]==seed.at(shift.size())){pick=m;break;}
            }
            if(pick<0)throw std::logic_error("anchor");
            reverse_corner::step(anchor,pick);shift+=LABEL[pick];
        }
        auto rp=reverse_corner::normalize(anchor);
        // Transform the original start into the anchor's coordinates.
        Board destination=goal();
        for(auto it=shift.rbegin();it!=shift.rend();it++)
            reverse_corner::step(destination,reverse_corner::move_rotate(reverse_corner::move_id(*it)^1,rp.rotation));
        Rim rim(destination,end);
    auto back=reverse_corner::to_reverse(seed,rp.rotation);
    JoinBeam normal(rp.board,h,stats,6),diverse(rp.board,h,stats,7);
    int lb=h(rp.board);bool ok=true;
    std::ostringstream trace;
    for(int k=0;k<6&&stats.expanded<1500000&&int(back.size()+shift.size())>lb;k++){
        auto& layer=k%2?diverse:normal;
        int weight=mode==3?(k%2?2:0):mode;
        layer.goal_rank(destination,weight);
        layer.rim=&rim;layer.offset=shift.size();
        if(layer.pass(k==0?8192:k==1?16384:32768,backbeam5::salt(k+2),end,back,ok,lb)){
            auto p=reverse_corner::from_reverse(back,rp.rotation);
            if(!replay(b,p)||p.size()>=path.size())throw std::logic_error("bad join");
            path=std::move(p);
        }
        trace<<weight<<':'<<stats.expanded<<':'<<path.size()<<';';
    }
    if(Clock::now()>=end||!replay(b,path)||(c.known>=0&&int(path.size())<c.known))
        throw std::logic_error("incomplete trial");
    std::ofstream f("results/goal-"+std::to_string(mode)+".csv",std::ios::app);
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f<<c.id<<','<<group<<','<<shard<<','<<names[mode]<<','<<cpu<<','<<shift<<','<<stats.expanded<<','
     <<std::fixed<<std::setprecision(6)<<elapsed()<<','<<path<<','<<trace.str()<<'\n';
    f.close();
}
int main(int argc,char**argv){try{
    if(argc!=6)return 1;
    int shard=std::stoi(argv[3]),rep=std::stoi(argv[4]);
    cpu_set_t allowed;CPU_ZERO(&allowed);
    if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(cpus.size()<4)return 3;
    auto all=read_cases(argv[2]);std::vector<Case> cases;
    if(all.size()!=496||rep<0||rep>1)return 4;
    auto input=seeds(argv[5]);
    for(int i=shard;i<(rep?128:496);i+=16)cases.push_back(all.at(i));
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    for(size_t i=0;i<cases.size();++i){
        for(int m=0;m<4;++m){
            auto pid=fork();if(pid<0)return 5;
            if(!pid){trial(cases[i],h,cpus[(i+shard+m)%4],m,rep,shard,input.at(cases[i].id));_exit(0);}
        }
        int bad=0;for(int j=0;j<4;j++){int w;if(wait(&w)<0||w)bad++;}
        if(bad)return 6;
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
