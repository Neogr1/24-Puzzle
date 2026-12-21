#include "search.hpp"
#include "root_bounded_dfs.hpp"
#include <unistd.h>
#include <sched.h>
#include <sys/wait.h>
#include <cerrno>
#include "join5.hpp"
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
struct Anchor {
    reverse_corner::Problem reverse;
    int offset;
    Rim rim;
    // Map original start and goal into coordinates in which the anchor is solved.
    static Board map(const Board& b,const Board& a,unsigned rotation){
        Board label{},dest{};
        for(int p=0;p<N;p++)label[a[p]]=reverse_corner::rotate(p,rotation);
        for(int p=0;p<N;p++)dest[reverse_corner::rotate(p,rotation)]=label[b[p]];
        return dest;
    }
    Anchor(const Board& b,const Board& a,int d,Time deadline):reverse(reverse_corner::normalize(a)),
        offset(d),rim(map(b,a,reverse.rotation),deadline){}
};
std::vector<std::pair<Board,int>> anchors(const Board& b,const std::string& seed){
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
        if(pick<0)throw std::logic_error("bad anchor");
        reverse_corner::step(anchor,pick);shift+=LABEL[pick];
    }
    std::vector<std::pair<Board,int>> a{{anchor,int(shift.size())}};
    for(int p:{0,4,20,24}){
        if(p==blank(anchor))continue;
        a.emplace_back(reverse_corner::shifted(b,p,true),md(blank(b),p));
    }
    std::stable_sort(a.begin()+1,a.end(),[](const auto& x,const auto& y){return x.second<y.second;});
    return a;
}
void trial(const Case& c,const Heuristic& h,int cpu,int ix,int shard){
    pin_to(cpu);
    auto start=Clock::now();
    auto t=join5::solve5(c.b,h);
    auto used=Clock::now()-start;
    const char* names[]={"forward","fixed","rotate"};
    for(int slot=0;slot<3;slot++){
        auto pid=fork();if(pid<0)throw std::runtime_error("fork");
        if(pid){
            int w;if(waitpid(pid,&w,0)!=pid||w)throw std::runtime_error("worker");
            continue;
        }
        int mode=(shard+ix+slot)%3;
        auto begin=Clock::now()-used,end=begin+std::chrono::milliseconds(29700);
        auto elapsed=[&]{return std::chrono::duration<double>(Clock::now()-begin).count();};
        std::string path=t.path;
        int low=t.lower;
        std::ostringstream events;
        uint64_t expanded=0;
        if(!mode){
            auto opt=backbeam5::warm(std::chrono::duration<double>(end-Clock::now()).count(),path);
            auto r=solve(c.b,h,opt);
            if(!r.found||r.path.size()>path.size())throw std::logic_error("forward");
            path=r.path;low=std::max(low,r.lower);expanded=r.expanded;
        }else{
            auto targets=anchors(c.b,t.path);
            std::array<std::unique_ptr<Anchor>,4> cache;
            BeamStats stats;
            for(int k=0;Clock::now()<end&&int(path.size())>low;k++){
                int j=mode==1?0:k%4;
                const auto& [target,d]=targets[j];
                if(!cache[j])cache[j]=std::make_unique<Anchor>(c.b,target,d,end);
                auto& a=*cache[j];
                auto back=reverse_corner::to_reverse(path,a.reverse.rotation);
                JoinBeam beam(a.reverse.board,h,stats,k%2?7:6);
                beam.rim=&a.rim;beam.offset=a.offset;beam.discount=20;
                bool ok=true;int lb=h(a.reverse.board);
                if(lb<int(back.size())+a.offset&&beam.pass(k==0?8192:32768,backbeam5::salt(k+2),end,back,ok,lb)){
                    auto p=reverse_corner::from_reverse(back,a.reverse.rotation);
                    if(p.size()>=path.size()||!replay(c.b,p))throw std::logic_error("join");
                    path=std::move(p);
                }
                events<<j<<':'<<d<<':'<<std::fixed<<std::setprecision(6)<<elapsed()<<':'<<path.size()<<';';
            }
            expanded=stats.expanded;
        }
        double sec=elapsed();
        if(!replay(c.b,path)||int(path.size())<low)throw std::logic_error("invalid result");
        std::ofstream f("results/long-"+std::to_string(shard)+".csv",std::ios::app);
        f.exceptions(std::ios::badbit|std::ios::failbit);
        f<<c.id<<','<<names[mode]<<','<<shard<<','<<slot<<','<<cpu<<','<<std::fixed<<std::setprecision(6)
         <<t.prefix<<','<<std::chrono::duration<double>(used).count()<<','<<sec<<','<<t.lower<<','<<low<<','
         <<expanded<<','<<t.seed<<','<<t.path<<','<<path<<','<<events.str()<<'\n';
        f.close();_exit(0);
    }
}
int main(int argc,char** argv){try{
    if(argc!=3)return 1;
    cpu_set_t allowed;CPU_ZERO(&allowed);
    if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    auto all=read_cases(argv[2]);
    if(all.size()!=253||cpus.size()<8)return 3;
    const int pick[]={29,245,100,219,194,126,154,132,70,7,80,249,174,189,251,43,0,143,221,236,52,21,222,59,184,178,78,77,128,232,204,163};
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    for(int shard=0;shard<8;shard++){
        auto pid=fork();if(pid<0)return 4;
        if(!pid){
            for(int j=shard;j<32;j+=8)trial(all.at(pick[j]),h,cpus[shard],j/8,shard);
            _exit(0);
        }
    }
    int bad=0;
    for(int j=0;j<8;j++){int w;if(wait(&w)<0||w)bad++;}
    return bad?5:0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
