#include "search.hpp"
#include "root_bounded_dfs.hpp"
#include <unistd.h>
#include <sched.h>
#include <sys/wait.h>
#include <cerrno>
#include "backbeam5.hpp"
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
void trial(const Case& c,const Heuristic& h,int cpu,int index,int group,int shard){
    pin_to(cpu);
    for(int slot=0;slot<2;slot++){
        int mode=(slot+index+shard+group)%2;
        auto pid=fork();if(pid<0)throw std::runtime_error("fork");
        if(pid){
            int w;if(waitpid(pid,&w,0)!=pid||w)throw std::runtime_error("child");
            continue;
        }
        backbeam5::Trial t;
        if(mode)t=backbeam5::solve5(c.b,h);
        else{
            auto start=Clock::now();
            auto o=backbeam5::warm(4.7,"");o.post_weight_until=2.;
            auto r=solve(c.b,h,o);
            if(!r.found)throw std::logic_error("warm");
            t.path=r.path;t.lower=r.lower;t.expanded=r.expanded;
            t.elapsed=std::chrono::duration<double>(Clock::now()-start).count();
        }
        if(!replay(c.b,t.path)||t.lower>int(t.path.size())||
           (c.known>=0&&(int(t.path.size())<c.known||t.lower>c.known)))throw std::logic_error("result");
        struct rusage usage{};if(getrusage(RUSAGE_SELF,&usage))throw std::runtime_error("rss");
        std::ofstream f("results/direct-"+std::to_string(mode)+".csv",std::ios::app);
        f.exceptions(std::ios::badbit|std::ios::failbit);
        f<<c.id<<','<<c.known<<','<<group<<','<<shard<<','<<(mode?"backbeam":"warm")<<','<<slot<<','<<cpu<<','
         <<std::fixed<<std::setprecision(6)<<t.prefix<<','<<t.elapsed<<','<<t.lower<<','<<t.expanded<<','
         <<usage.ru_maxrss<<','<<t.source<<','<<t.cut<<','<<t.seed<<','<<t.path<<'\n';
        f.close();_exit(0);
    }
}
int main(int argc,char**argv){try{
    if(argc!=5)return 1;
    int shard=std::stoi(argv[3]),rep=std::stoi(argv[4]);
    cpu_set_t allowed;CPU_ZERO(&allowed);
    if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(cpus.size()<4)return 3;
    auto all=read_cases(argv[2]);std::vector<Case> cases;
    if(all.size()!=496||rep<0||rep>1)return 4;
    for(int i=shard+(rep?384:0);i<496;i+=16)cases.push_back(all.at(i));
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    for(size_t i=0;i<cases.size();i++)trial(cases[i],h,cpus[(i+rep+shard)%4],i,rep,shard);
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
