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
// Run the common Live20 stage once, then fork the same history and clock.
void trial(const Case& c,const Heuristic& h,const std::vector<int>& cpus,int rep,int shard,int index){
    const char* names[]={"last","early","split","extra"};
    pin_to(cpus[(index+shard)%4]);
    std::string history[3];
    Trace tr;tr.end=tr.start+std::chrono::milliseconds(4700);
    Outcome a;a.lower=h(c.b);
    BeamStats st;std::ostringstream log;
    std::ostringstream changes;
    {
        LayerBeam beam(c.b,h,st,6),diverse(c.b,h,st,7);
        const size_t widths[]={512,2048,8192,32768};
        for(unsigned stage=0;Clock::now()<tr.end && (!a.found||int(a.path.size())>a.lower);++stage){
            size_t width=stage<4?widths[stage]:65536;
            diverse.discount=stage==3?20:-1;
            auto start=tr.elapsed();auto base=st.expanded,layers=st.layers;
            (stage%2?diverse:beam).pass(width,0x24c0ffeeULL+uint64_t(stage)*0x9e3779b97f4a7c15ULL,tr.end,a.path,a.found,a.lower);
            double stop=tr.elapsed();
            if(stage<3)history[stage]=a.path;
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
    auto cp=reverse_corner::first(b,seed);
    std::string alt;int chosen=-1;
    // Prefer the 8192 checkpoint. Fall back only to an earlier, distinct corner.
    for(int j=2;j>=0;j--){
        if(history[j].empty())continue;
        auto ep=reverse_corner::first(b,history[j]);
        if(ep.found&&(!cp.found||ep.board!=cp.board)){
            alt=history[j];chosen=j;break;
        }
    }
    if(chosen>=0&&!replay(b,alt))throw std::logic_error("invalid alternate");
    for(int mode=0;mode<4;mode++){
        auto pid=fork();if(pid<0)throw std::runtime_error("fork");
        if(pid)continue;
        int cpu=cpus[(index+shard+mode)%4];pin_to(cpu);
        tr.observe(beam_sec,seed.size());
        std::string candidate1,candidate2;
        auto reverse=[&](const std::string& source,double budget,std::string& candidate){
            if(int(out.path.size())<=out.lower||left(end)<=.2)return;
            auto point=reverse_corner::first(b,source);
            if(!point.found)return;
            auto rp=reverse_corner::normalize(point.board);
            auto witness=reverse_corner::to_reverse(source.substr(point.cut),rp.rotation);
            auto o=warm_config(std::min(budget,left(end)),witness);
            auto r=solve(rp.board,h,o);
            if(!r.found||r.path.size()>witness.size())throw std::logic_error("lost reverse incumbent");
            candidate=source.substr(0,point.cut)+reverse_corner::from_reverse(r.path,rp.rotation);
            if(!replay(b,candidate))throw std::logic_error("bad reverse witness");
            if(candidate.size()<out.path.size())out.path=candidate;
            tr.observe(tr.elapsed(),out.path.size());
            if(point.cut==0)out.lower=std::max(out.lower,r.lower);
        };
        if(chosen<0||mode==0)reverse(seed,8,candidate1);
        else if(mode==1)reverse(alt,8,candidate2);
        else {
            reverse(seed,mode==2?4:8,candidate1);
            reverse(alt,4,candidate2);
        }
        auto mid=out.path;
        auto reverse_end=tr.elapsed();
        if(!out.found||int(out.path.size())>out.lower)merge_forward(out,b,h,end,tr);
        out.lower=std::max(out.lower,inv);
        if(out.found&&out.lower>int(out.path.size()))throw std::logic_error("invalid Rev8 bound");
    
        double elapsed=tr.elapsed();
        if(!a.found||!replay(c.b,a.path)||a.lower>int(a.path.size())||
           (c.known>=0&&(int(a.path.size())<c.known||a.lower>c.known)))throw std::logic_error("invalid result");
        std::ofstream f("results/pace-"+std::to_string(mode)+".csv",std::ios::app);
        f.exceptions(std::ios::badbit|std::ios::failbit);
        f<<c.id<<','<<c.known<<','<<rep<<','<<shard<<','<<names[mode]<<','<<cpu<<','<<std::fixed<<std::setprecision(6)<<elapsed<<','<<a.lower<<','<<st.expanded<<','<<a.path<<','<<log.str()<<','<<changes.str()<<','<<seed<<','<<beam_sec<<','<<history[0]<<','<<history[1]<<','<<history[2]<<','<<chosen<<','<<candidate1<<','<<candidate2<<','<<mid<<','<<reverse_end<<'\n';
        f.close();_exit(0);
    }
    int bad=0;
    for(int k=0;k<4;k++){int w;if(wait(&w)<0||w)bad++;}
    if(bad)throw std::runtime_error("child failed");
}
int main(int argc,char**argv){try{
    if(argc!=5)return 1;
    int shard=std::stoi(argv[3]),rep=std::stoi(argv[4]);
    cpu_set_t allowed;CPU_ZERO(&allowed);
    if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(cpus.size()<4)return 3;
    auto all=read_cases(argv[2]);std::vector<Case> cases;
    const int sample[]={208,68,246,191,223,178,2,104,66,244,11,140,75,53,221,197,34,32,238,233,83,122,117,226,63,77,209,218,123,38,230,112,220,39,126,217,93,49,59,84,213,203,3,135,73,184,56,10,194,177,69,71,224,154,225,107,173,20,186,60,105,61,4,188,193,132,95,79,216,85,16,130,201,110,43,176,196,138,36,195,242,147,18,86,102,80,9,205,101,248,1,21,92,6,237,26,131,190,207,243,106,25,65,15,160,163,245,148,187,58,232,159};
    for(int i=shard;i<112;i+=16)cases.push_back(all.at(sample[i]));
    if(rep)std::reverse(cases.begin(),cases.end());
    if(cases.size()!=7)return 4;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    for(size_t i=0;i<cases.size();i++)trial(cases[i],h,cpus,rep,shard,i);
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
