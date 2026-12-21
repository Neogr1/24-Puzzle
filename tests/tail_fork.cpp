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
double left(Time end){return std::chrono::duration<double>(end-Clock::now()).count();}
Options warm_config(double sec,const std::string& path){
    Options o;o.seconds=sec;o.nodes=32000000;
    o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
    o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;o.post_weight_until=std::min(2.,sec*.4);o.branch_stats=true;
    o.initial_path=path;return o;
}

uint64_t salt(unsigned stage){return 0x24c0ffeeULL+uint64_t(stage)*0x9e3779b97f4a7c15ULL;}
void trial(const Case& c,const Heuristic& h,int cpu,int index,int group,int shard){
    pin_to(cpu);
    const auto start=Clock::now(),limit=start+std::chrono::milliseconds(4700);
    const int lower=h(c.b);
    std::string seed,history[3];bool found=false;BeamStats base;
    size_t prefix_changes=0;
    {
        LayerBeam normal(c.b,h,base,6),diverse(c.b,h,base,7);
        const size_t widths[]={512,2048,8192,32768};
        for(int j=0;j<4&&Clock::now()<limit&&(!found||int(seed.size())>lower);j++){
            diverse.discount=j==3?20:-1;
            (j%2?diverse:normal).pass(widths[j],salt(j),limit,seed,found,lower);
            if(j<3)history[j]=seed;
        }
        prefix_changes=diverse.changes.size();
    }
    const auto spent=Clock::now()-start;
    if(!found||!replay(c.b,seed))throw std::logic_error("seed");
    const char* names[]={"live","resize","forward","reverse","rank8","backbeam"};
    // Sequential forks use an identical seed, cpu and residual budget.
    for(int slot=0;slot<6;slot++){
        int mode=(slot+index+shard+group)%6;
        auto pid=fork();if(pid<0)throw std::runtime_error("fork");
        if(pid){
            int w;if(waitpid(pid,&w,0)!=pid||w)throw std::runtime_error("child failed");
            continue;
        }
        const auto resumed=Clock::now(),end=resumed+(limit-start)-spent;
        std::string path=seed,source;BeamStats st;uint64_t expanded=0;
        int low=lower,which=-1,cut=-1;double first_gain=-1;
        auto mark=[&](){
            if(first_gain<0&&path.size()<seed.size())
                first_gain=std::chrono::duration<double>(spent+Clock::now()-resumed).count();
        };
        auto forward=[&](){
            double t=left(end);if(t<=.10||int(path.size())<=low)return;
            auto o=warm_config(t,path);
            auto r=solve(c.b,h,o);
            if(!r.found||r.path.size()>path.size())throw std::logic_error("forward");
            path=r.path;low=std::max(low,r.lower);expanded+=r.expanded;mark();
        };
        size_t changes=0;
        if(mode==2)forward();
        else if(mode==3||mode==5){
            for(int j=3;j>=0;j--){
                auto &p=j==3?seed:history[j];
                if(!p.empty()&&reverse_corner::first(c.b,p).found){which=j;source=p;break;}
            }
            if(which>=0&&left(end)>.10&&int(path.size())>low){
                auto cp=reverse_corner::first(c.b,source);cut=int(cp.cut);
                auto rp=reverse_corner::normalize(cp.board);
                auto suffix=reverse_corner::to_reverse(source.substr(cut),rp.rotation);
                if(mode==3){
                    auto o=warm_config(left(end),suffix);
                    auto r=solve(rp.board,h,o);
                    if(!r.found||r.path.size()>suffix.size())throw std::logic_error("reverse");
                    suffix=r.path;expanded+=r.expanded;
                    if(cut==0)low=std::max(low,r.lower);
                }else{
                    bool ok=true;int lb=h(rp.board);
                    LayerBeam normal(rp.board,h,st,6),diverse(rp.board,h,st,7);
                    for(int k=0;Clock::now()<end&&int(suffix.size())>lb;k++){
                        auto& layer=k%2?diverse:normal;
                        layer.discount=20;
                        layer.pass(k==0?8192:k==1?32768:65536,salt(k+2),end,suffix,ok,lb);
                        auto candidate=source.substr(0,cut)+reverse_corner::from_reverse(suffix,rp.rotation);
                        if(candidate.size()<path.size()){path=candidate;mark();}
                    }
                    changes=normal.changes.size()+diverse.changes.size();
                }
                auto candidate=source.substr(0,cut)+reverse_corner::from_reverse(suffix,rp.rotation);
                if(candidate.size()<path.size()){path=candidate;mark();}
            }
            forward();
        }else{
            LayerBeam normal(c.b,h,st,6),diverse(c.b,h,st,7),alt(c.b,h,st,8);
            bool ok=true;
            for(unsigned k=4;Clock::now()<end&&int(path.size())>low;k++){
                auto& layer=mode==4?alt:(k%2?diverse:normal);
                layer.discount=mode==0?-1:20;
                layer.pass(mode==4&&k==4?16384:65536,salt(k),end,path,ok,low);
                mark();
            }
            changes=normal.changes.size()+diverse.changes.size()+alt.changes.size();
        }
        double elapsed=std::chrono::duration<double>(spent+Clock::now()-resumed).count();
        if(!replay(c.b,path)||low>int(path.size())||path.size()>seed.size()||
           (c.known>=0&&(int(path.size())<c.known||low>c.known)))throw std::logic_error("result");
        std::ofstream f("results/tail-"+std::to_string(mode)+".csv",std::ios::app);
        f.exceptions(std::ios::badbit|std::ios::failbit);
        f<<c.id<<','<<c.known<<','<<group<<','<<shard<<','<<names[mode]<<','<<slot<<','<<cpu<<','
         <<std::fixed<<std::setprecision(6)<<std::chrono::duration<double>(spent).count()<<','<<elapsed<<','
         <<lower<<','<<low<<','<<base.expanded<<','<<prefix_changes<<','<<expanded+st.expanded<<','
         <<st.passes<<','<<changes<<','<<which<<','<<cut<<','<<first_gain<<','
         <<history[0]<<','<<history[1]<<','<<history[2]<<','<<seed<<','<<path<<'\n';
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
    const int pub[]={24,347,36,349,228,287,34,119,482,120,67,383,27,479,99,135,329,336,257,267,394,111,315,54,76,417,261,222,9,320,455,200,260,140,95,341,433,37,90,220,461,342,297,208,268,454,75,270,355,116,294,424,374,488,0,290,18,158,337,367,84,493,328,113,410,431,160,408,370,322,471,306,437,412,151,73,52,41,254,224,484,134,191,141,324,144,457,364,319,378,438,357,197,214,277,291,246,308,88,348,397,217,192,283,326,286,48,25,39,340,335,211,462,32,305,275,323,382,392,288,229,443,104,368,221,70,79,372};
    if(all.size()!=496||rep<0||rep>1)return 4;
    for(int i=shard;i<(rep?192:128);i+=16)cases.push_back(all.at(rep?i:pub[i]));
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    for(size_t i=0;i<cases.size();i++)trial(cases[i],h,cpus[(i+rep+shard)%4],i,rep,shard);
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
