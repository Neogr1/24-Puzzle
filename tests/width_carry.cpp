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
void merge_forward(Outcome& out,const Board& b,const Heuristic& h,Time end,Trace& trace){
    double sec=left(end);if(sec<=.1)return;
    auto o=warm_config(sec,out.path);
    trace.prior_lower=std::max(out.lower,reverse_corner::lower(b,h));
    o.handoff=[&](const Result& r){return trace.separate(r);};
    double stamp=trace.elapsed();auto r=solve(b,h,o);
    if(out.found&&(!r.found||r.path.size()>out.path.size()))throw std::logic_error("lost forward incumbent");
    if(r.found){
        if(!replay(b,r.path))throw std::logic_error("bad forward witness");
        for(auto [t,len]:r.incumbent.events)trace.observe(stamp+t,len);
        trace.observe(trace.elapsed(),r.path.size());out.path=std::move(r.path);out.found=true;
    }
    out.lower=std::max(out.lower,r.lower);out.expanded+=r.expanded;out.peak=std::max(out.peak,r.peak_nodes);
}
// Reproduce Rev8's initial beam (5s), normalized corner reverse (up to 8s),
// and packed adaptive Warm2. No historical incumbent is read.

// Return the largest tested width predicted to fit given one completed 8192 pass.
// This is only a work estimate; the outer wall deadline remains authoritative.
size_t fit_width(double remaining,double unit,size_t ceiling){
    for(size_t w:{65536u,49152u,32768u,24576u,16384u,12288u})
        if(w<=ceiling && unit*1.2*(w/8192.)<=remaining)return w;
    return 12288;
}
void trial(const Case& c,const Heuristic& h,int cpu,int mode,int rep,int shard){
    const char* names[]={"orig","keep","live6","live20"};
    pin_to(cpu);
    Trace tr;tr.end=tr.start+std::chrono::milliseconds(4700);
    Outcome a;a.lower=h(c.b);
    BeamStats st;std::ostringstream log;
    double unit=0;std::ostringstream changes;
    {
        LayerBeam beam(c.b,h,st,6),diverse(c.b,h,st,7);
        const size_t widths[]={512,2048,8192,32768};
        for(unsigned stage=0;Clock::now()<tr.end && (!a.found||int(a.path.size())>a.lower);++stage){
            size_t width=stage<4?widths[stage]:65536;
            if(stage==3 && mode==1 && unit*4.0>left(tr.end))
                width=fit_width(left(tr.end),unit,width);
            diverse.discount=(stage==3 && mode>=2)?(mode==2?6:20):-1;
            auto start=tr.elapsed();auto base=st.expanded,layers=st.layers;
            (stage%2?diverse:beam).pass(width,0x24c0ffeeULL+uint64_t(stage)*0x9e3779b97f4a7c15ULL,tr.end,a.path,a.found,a.lower);
            double stop=tr.elapsed();
            if(stage==2)unit=stop-start;
            if(stage==3)for(auto [depth,w]:diverse.changes)changes<<depth<<':'<<w<<';';
            log<<std::fixed<<std::setprecision(6)<<stage<<':'<<width<<':'<<start<<':'<<stop<<':'<<st.expanded-base<<':'<<st.layers-layers<<':'<<a.path.size()<<';';
        }
    }
    std::string seed=a.path;
    if(!a.found||!replay(c.b,seed))throw std::logic_error("invalid seed");
    double beam_sec=tr.elapsed();
    tr.end=tr.start+std::chrono::milliseconds(29700);
    auto end=tr.end;auto& out=a;const auto& b=c.b;
    int inv=reverse_corner::lower(b,h);
    if(out.found&&int(out.path.size())>out.lower&&left(end)>.2){
        auto cp=reverse_corner::first(b,out.path);
        if(cp.found){
            auto rp=reverse_corner::normalize(cp.board);
            auto witness=reverse_corner::to_reverse(out.path.substr(cp.cut),rp.rotation);
            auto o=warm_config(std::min(8.,left(end)),witness);
            auto stamp=tr.elapsed();auto r=solve(rp.board,h,o);
            if(!r.found||r.path.size()>witness.size())throw std::logic_error("lost reverse incumbent");
            auto candidate=out.path.substr(0,cp.cut)+reverse_corner::from_reverse(r.path,rp.rotation);
            if(!replay(b,candidate))throw std::logic_error("bad reverse witness");
            for(auto [t,len]:r.incumbent.events)tr.observe(stamp+t,len+cp.cut);
            tr.observe(tr.elapsed(),candidate.size());out.path=std::move(candidate);
            if(cp.cut==0)out.lower=std::max(out.lower,r.lower);
            out.expanded+=r.expanded;out.peak=std::max(out.peak,r.peak_nodes);
        }
    }
    if(!out.found||int(out.path.size())>out.lower)merge_forward(out,b,h,end,tr);
    out.lower=std::max(out.lower,inv);
    if(out.found&&out.lower>int(out.path.size()))throw std::logic_error("invalid Rev8 bound");

    double elapsed=tr.elapsed();
    if(!a.found||!replay(c.b,a.path)||a.lower>int(a.path.size())||
       (c.known>=0&&(int(a.path.size())<c.known||a.lower>c.known)))throw std::logic_error("invalid result");
    std::ofstream f("results/pace-"+std::to_string(mode)+".csv",std::ios::app);
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f<<c.id<<','<<c.known<<','<<rep<<','<<shard<<','<<names[mode]<<','<<cpu<<','<<std::fixed<<std::setprecision(6)<<elapsed<<','<<a.lower<<','<<st.expanded<<','<<a.path<<','<<log.str()<<','<<changes.str()<<','<<seed<<','<<beam_sec<<'\n';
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
    const int sample[]={174,169,204,57,235,247,91,47,251,121,48,252,229,162,144,31,181,7,134,125,45,146,13,172,19,156,94,202,182,118,240,46,222,96,250,108,72,137,145,22,164,228,89,155,115,100,133,113,17,142,114,211,51,153,185,212,70,28,168,215,166,97,88,149,127,170,141,165,152,76,37,219,103,55,67,24,198,64,35,179,151,30,0,42,129,234,116,136,241,87,210,33,143,14,183,161,175,124,199,109,239,98,23,200,139,12,44,29,206,157,5,120,52,249,158,50,8,150,27,192,227,171,231,128,214,180,54,236};
    for(int i=shard;i<128;i+=16)cases.push_back(all.at(sample[i]));
    if(rep)std::reverse(cases.begin(),cases.end());
    if(cases.size()!=8)return 4;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    int count=4;
    for(size_t i=0;i<cases.size();i+=4/count){
        int started=0;
        for(int j=0;j<4&&i+j/count<cases.size();j++){
            auto pid=fork();if(pid<0)return 5;
            if(pid==0){
                trial(cases[i+j/count],h,cpus[(i+shard+j+2*rep)%4],j%count,rep,shard);
                _exit(0);
            }
            started++;
        }
        int bad=0;for(int k=0;k<started;k++){int w;if(wait(&w)<0||w)bad++;}
        if(bad)return 6;
        std::cerr<<rep<<"s batch "<<i<<" passed\n";
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
