#include "search.hpp"
#include "root_bounded_dfs.hpp"
#include <unistd.h>
#include <sched.h>
#include <sys/wait.h>
#include <cerrno>
#include "timed_layer.hpp"
#include "reverse_corner.hpp"
#include "edge_exhaustion.hpp"
#include "join_layer.hpp"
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
    const char* names[]={"live","forward","reverse","backbeam","join"};
    // Sequential forks use an identical seed, cpu and residual budget.
    for(int slot=0;slot<5;slot++){
        int mode=(slot+index+shard+group)%5;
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
        if(mode==4){
            if(left(end)>.10&&int(path.size())>low){
                // Stay on the incumbent for as long as an anchor is reachable in 4 moves.
                Board anchor=c.b;std::string shift;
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
                JoinBeam normal(rp.board,h,st,6),diverse(rp.board,h,st,7);
                bool ok=true;int lb=h(rp.board);
                for(int k=0;Clock::now()<end&&int(back.size())>low&&int(back.size()+shift.size())>lb;k++){
                    auto& layer=k%2?diverse:normal;
                    layer.rim=&rim;layer.offset=int(shift.size());layer.discount=20;
                    if(layer.pass(k==0?8192:k==1?32768:65536,salt(k+2),end,back,ok,lb)){
                        auto p=reverse_corner::from_reverse(back,rp.rotation);
                        if(!replay(c.b,p)||p.size()>=path.size())throw std::logic_error("join");
                        path=std::move(p);mark();
                    }
                }
                changes=normal.changes.size()+diverse.changes.size();
            }
        }
        else if(mode==1)forward();
        else if(mode==2||mode==3){
            for(int j=3;j>=0;j--){
                auto &p=j==3?seed:history[j];
                if(!p.empty()&&reverse_corner::first(c.b,p).found){which=j;source=p;break;}
            }
            if(which>=0&&left(end)>.10&&int(path.size())>low){
                auto cp=reverse_corner::first(c.b,source);cut=int(cp.cut);
                auto rp=reverse_corner::normalize(cp.board);
                auto suffix=reverse_corner::to_reverse(source.substr(cut),rp.rotation);
                if(mode==2){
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
            LayerBeam normal(c.b,h,st,6),diverse(c.b,h,st,7);
            bool ok=true;
            for(unsigned k=4;Clock::now()<end&&int(path.size())>low;k++){
                auto& layer=k%2?diverse:normal;
                layer.discount=-1;
                layer.pass(65536,salt(k),end,path,ok,low);
                mark();
            }
            changes=normal.changes.size()+diverse.changes.size();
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
    const int pub[]={339,129,61,359,147,325,361,381,103,446,251,63,459,112,226,421,110,453,327,156,62,29,284,65,155,426,121,81,107,452,448,321,207,177,69,50,436,17,395,3,21,6,350,74,396,82,56,389,354,316,281,154,250,136,279,439,386,28,47,19,477,8,30,356,441,195,127,362,473,313,450,60,23,413,13,495,1,302,311,262,98,45,247,303,253,469,494,416,429,492,409,248,139,5,458,94,180,376,351,124,92,157,366,256,219,403,167,225,369,317,309,243,164,258,272,299,371,171,202,91,230,425,300,444,146,149,269,478};
    if(all.size()!=496||rep<0||rep>1)return 4;
    for(int i=shard;i<(rep?192:128);i+=16)cases.push_back(all.at(rep?i+192:pub[i]));
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    for(size_t i=0;i<cases.size();i++)trial(cases[i],h,cpus[(i+rep+shard)%4],i,rep,shard);
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
