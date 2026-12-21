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
using backbeam5::salt;
struct Eval{
    const Board& board;
    const Heuristic& h;
    Time begin=Clock::now(),end=begin+std::chrono::milliseconds(4700);
    BeamStats stats;
    int lb=h(board);
    bool found=false;
    std::string path,first,mid;
    double checkpoint=0,build=0,first_hit=-1;
    size_t rim_size=0;
    int offset=-1,reverse_passes=0,hit_depth=-1;
    double elapsed()const{return std::chrono::duration<double>(Clock::now()-begin).count();}
    void small(){
        LayerBeam normal(board,h,stats,6),diverse(board,h,stats,7);
        const size_t widths[]={512,2048,8192};
        for(int j=0;j<3&&Clock::now()<end&&(!found||int(path.size())>lb);j++){
            (j%2?diverse:normal).pass(widths[j],salt(j),end,path,found,lb);
        }
        if(!found||!replay(board,path))throw std::logic_error("invalid seed");
        first=path;
    }
    void wide(int reserve_ms){
        const auto deadline=end-std::chrono::milliseconds(reserve_ms);
        if(Clock::now()<deadline&&int(path.size())>lb){
            LayerBeam diverse(board,h,stats,7);diverse.discount=20;
            diverse.pass(32768,salt(3),deadline,path,found,lb);
        }
        mid=path;checkpoint=elapsed();
    }
    void finish(bool alternate){
        if(end-Clock::now()<=std::chrono::milliseconds(100)||int(path.size())<=lb){
            if(alternate)wide(0);
            return;
        }
        Board anchor=board;std::string shift;
        auto dist=[](int p){return std::min(p/5,4-p/5)+std::min(p%5,4-p%5);};
        while(!reverse_corner::corner(blank(anchor))){
            int z=blank(anchor),pick=-1;
            for(int m=0;m<4;m++){
                int q=neighbor(z,m);
                if(q<0||int(shift.size())+1+dist(q)>4)continue;
                if(pick<0||dist(q)<dist(neighbor(z,pick)))pick=m;
                if(LABEL[m]==path.at(shift.size())){pick=m;break;}
            }
            if(pick<0)throw std::logic_error("bad anchor");
            reverse_corner::step(anchor,pick);shift+=LABEL[pick];
        }
        offset=shift.size();
        auto rp=reverse_corner::normalize(anchor);
        Board destination=goal();
        for(auto it=shift.rbegin();it!=shift.rend();it++)
            reverse_corner::step(destination,reverse_corner::move_rotate(reverse_corner::move_id(*it)^1,rp.rotation));
        auto before=elapsed();
        Rim rim(destination,end);build=elapsed()-before;rim_size=rim.ends.size();
        auto back=reverse_corner::to_reverse(path,rp.rotation);
        JoinBeam normal(rp.board,h,stats,6),diverse(rp.board,h,stats,7);
        int lower=h(rp.board);bool ok=true;
        for(int k=0;Clock::now()<end&&int(back.size())>lb&&int(back.size())+offset>lower;k++){
            auto& layer=k%2?diverse:normal;
            layer.rim=&rim;layer.offset=offset;layer.discount=20;
            ++reverse_passes;
            if(layer.pass(k==0?8192:k==1?32768:65536,salt(k+2),end,back,ok,lower)){
                auto p=reverse_corner::from_reverse(back,rp.rotation);
                if(!replay(board,p)||p.size()>=path.size())throw std::logic_error("bad join");
                path=std::move(p);
                if(first_hit<0){first_hit=elapsed();hit_depth=layer.hit;}
            }
            if(alternate&&k==0){
                wide(0);
                back=reverse_corner::to_reverse(path,rp.rotation);
            }
        }
        if(alternate&&mid.empty())wide(0);
    }
};
// A fork inherits the exact prefix. Each branch runs alone on the parent's CPU.
void trial(const Case& c,const Heuristic& h,int cpu,int index,int group,int shard,bool radius){
    pin_to(cpu);
    Eval e{c.b,h};e.small();
    if(radius)e.wide(0);
    const auto spent=Clock::now()-e.begin;
    const char* budgets[]={"base","save8","save12","alternate"};
    const char* rims[]={"base","r6","r8","r12"};
    for(int slot=0;slot<4;slot++){
        int m=(slot+index+shard+group)%4;
        auto pid=fork();if(pid<0)throw std::runtime_error("fork");
        if(pid){
            int w;if(waitpid(pid,&w,0)!=pid||w)throw std::runtime_error("child");
            continue;
        }
        e.begin=Clock::now()-spent;e.end=e.begin+std::chrono::milliseconds(4700);
        if(radius){
            const int sizes[]={10,6,8,12};Rim::radius=sizes[m];
        }else if(m!=3)e.wide(m==1?800:m==2?1200:0);
        e.finish(!radius&&m==3);
        double t=e.elapsed();
        if(!replay(c.b,e.mid)||!replay(c.b,e.path)||e.path.size()>e.mid.size()||e.mid.size()>e.first.size()||
           int(e.path.size())<e.lb||(c.known>=0&&int(e.path.size())<c.known))throw std::logic_error("bad path");
        struct rusage usage{};getrusage(RUSAGE_SELF,&usage);
        std::ofstream f("results/study-"+std::to_string(shard)+".csv",std::ios::app);
        f.exceptions(std::ios::badbit|std::ios::failbit);
        f<<c.id<<','<<c.known<<','<<group<<','<<shard<<','<<(radius?rims:budgets)[m]<<','<<slot<<','<<cpu<<','
         <<std::fixed<<std::setprecision(6)<<std::chrono::duration<double>(spent).count()<<','<<e.checkpoint<<','
         <<t<<','<<e.lb<<','<<e.stats.expanded<<','<<usage.ru_maxrss<<','<<Rim::radius<<','<<e.build<<','
         <<e.rim_size<<','<<e.offset<<','<<e.reverse_passes<<','<<e.first_hit<<','<<e.hit_depth<<','
         <<e.first<<','<<e.mid<<','<<e.path<<'\n';
        f.close();_exit(0);
    }
}
int main(int argc,char**argv){try{
    if(argc!=6)return 1;
    int shard=std::stoi(argv[3]),group=std::stoi(argv[4]);
    bool radius=std::string(argv[5])=="radius";
    bool local=std::string(argv[5])=="local";
    cpu_set_t allowed;CPU_ZERO(&allowed);
    if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    auto all=read_cases(argv[2]);
    if(all.size()!=496||cpus.empty())return 3;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    auto run=[&](int j){
        int size=local?96:128,stride=local?8:16,offset=local?0:group==0?0:128;
        for(int i=j;i<size;i+=stride)
            trial(all.at(offset+i),h,cpus[local?j:(i/stride+j+group)%cpus.size()],i/stride,group,j,radius);
    };
    if(local){
        if(cpus.size()<8)return 4;
        for(int j=0;j<8;j++){
            auto pid=fork();if(pid<0)return 5;
            if(!pid){run(j);_exit(0);}
        }
        int failures=0;for(int j=0;j<8;j++){int w;if(wait(&w)<0||w)failures++;}
        return failures?6:0;
    }
    run(shard);return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
