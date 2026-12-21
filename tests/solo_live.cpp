#include "search.hpp"
#include "root_bounded_dfs.hpp"
#include <unistd.h>
#include <sched.h>
#include <sys/wait.h>
#include <cerrno>
#include "timed_layer.hpp"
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
struct Trace{

    int threshold=6, prior_lower=0, pre_lower=-1, pre_length=-1;
    double min_time=30,split=-1;
    uint64_t pre_expanded=0;

    Time end;
    std::string witness;
    bool separate(const Result& r){
        if(!r.found||elapsed()<min_time||end-Clock::now()<std::chrono::seconds(2))return false;
        int low=std::max(r.lower,prior_lower),upper=int(r.path.size());
        if(upper<=low||upper-low>threshold)return false;
        split=elapsed();pre_length=upper;pre_lower=low;witness=r.path;pre_expanded=r.expanded;
        return true;
    }
    Time start=Clock::now();std::vector<std::pair<double,int>> events;
    double elapsed()const{return std::chrono::duration<double>(Clock::now()-start).count();}
    void observe(double t,int len){
        if(events.empty()||len<events.back().second){
            if(!events.empty()&&t<events.back().first)throw std::logic_error("trace time");
            events.emplace_back(t,len);
        }
    }
};
double left(Time end){return std::chrono::duration<double>(end-Clock::now()).count();}
Options warm_config(double sec,const std::string& path){
    Options o;o.seconds=sec;o.nodes=32000000;
    o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
    o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;o.post_weight_until=std::min(2.,sec*.4);o.branch_stats=true;
    o.initial_path=path;return o;
}
struct Outcome {std::string path;bool found=false;int lower=0;uint64_t expanded=0;size_t peak=0;};
void trial(const Case& c,const Heuristic& h,int cpu,int mode,int rep,int shard){
    const char* names[]={"orig","warm","live24","live20"};
    pin_to(cpu);
    Trace tr;tr.end=tr.start+std::chrono::milliseconds(4700);
    Outcome a;a.lower=h(c.b);
    BeamStats st;std::ostringstream log;
    std::ostringstream changes;
    if(mode==1){
        auto o=warm_config(left(tr.end),"");o.post_weight_until=2.;
        auto r=solve(c.b,h,o);
        a.found=r.found;a.path=r.path;a.lower=std::max(a.lower,r.lower);st.expanded=r.expanded;
    }else{
        LayerBeam beam(c.b,h,st,6),diverse(c.b,h,st,7);
        const size_t widths[]={512,2048,8192,32768};
        for(unsigned stage=0;Clock::now()<tr.end && (!a.found||int(a.path.size())>a.lower);++stage){
            size_t width=stage<4?widths[stage]:65536;
            diverse.discount=(stage==3 && mode>=2)?(mode==2?24:20):-1;
            auto start=tr.elapsed();auto base=st.expanded,layers=st.layers;
            (stage%2?diverse:beam).pass(width,0x24c0ffeeULL+uint64_t(stage)*0x9e3779b97f4a7c15ULL,tr.end,a.path,a.found,a.lower);
            double stop=tr.elapsed();
            if(stage==3)for(auto [depth,w]:diverse.changes)changes<<depth<<':'<<w<<';';
            log<<std::fixed<<std::setprecision(6)<<stage<<':'<<width<<':'<<start<<':'<<stop<<':'<<st.expanded-base<<':'<<st.layers-layers<<':'<<a.path.size()<<';';
        }
    }
    a.lower=std::max(a.lower,reverse_corner::lower(c.b,h));
    double elapsed=tr.elapsed();
    if(!a.found||!replay(c.b,a.path)||a.lower>int(a.path.size())||
       (c.known>=0&&(int(a.path.size())<c.known||a.lower>c.known)))throw std::logic_error("invalid result");
    std::ofstream f("results/pace-"+std::to_string(mode)+".csv",std::ios::app);
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f<<c.id<<','<<c.known<<','<<rep<<','<<shard<<','<<names[mode]<<','<<cpu<<','<<std::fixed<<std::setprecision(6)<<elapsed<<','<<a.lower<<','<<st.expanded<<','<<a.path<<','<<log.str()<<','<<changes.str()<<'\n';
    f.close();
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
    const int indices[2][128]={
        {427,429,401,492,410,274,126,335,248,343,387,3,417,118,181,428,316,57,132,250,245,473,119,231,386,307,236,127,88,79,63,426,156,273,28,443,494,233,375,103,196,257,345,424,466,27,2,304,280,164,365,105,46,380,252,437,355,341,333,491,234,467,73,391,220,50,315,374,470,166,421,451,371,261,362,146,356,422,83,297,487,408,55,133,221,176,305,259,368,409,125,272,36,412,405,111,177,325,104,392,406,277,131,106,186,258,260,460,351,290,101,322,239,25,11,281,265,288,489,64,122,311,109,476,224,194,34,263},
        {452,297,405,55,96,288,151,379,6,416,232,485,200,189,275,207,423,425,176,47,335,45,22,50,393,75,252,52,446,67,317,295,220,277,348,246,445,239,142,57,458,344,148,413,251,13,94,327,153,422,97,266,173,149,418,419,81,117,308,179,249,473,170,441,362,15,121,415,184,311,306,89,414,222,233,240,258,165,11,319,248,119,234,18,30,435,65,360,211,264,440,154,368,313,39,59,128,340,370,442,302,91,244,107,102,453,430,127,131,156,42,2,210,407,199,64,333,467,459,212,279,110,87,198,284,9,392,426}
    };
    for(int i=shard;i<128;i+=16)cases.push_back(all.at(indices[rep][i]));
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    for(size_t i=0;i<cases.size();i++){
        // Alternate order and use the same logical CPU. Wait before the next policy.
        for(int j=0;j<2;j++){
            auto pid=fork();if(pid<0)return 5;
            if(pid==0){
                int mode=(i+shard+rep+j)%2?3:1;
                trial(cases[i],h,cpus[(i+shard)%4],mode,rep,shard);
                _exit(0);
            }
            int w;if(waitpid(pid,&w,0)!=pid||w)return 6;
        }
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
