#include "search.hpp"
#include "root_bounded_dfs.hpp"
#include <unistd.h>
#include <sched.h>
#include <sys/wait.h>
#include <cerrno>
#include "layer_beam.hpp"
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
struct Features{
    int n=0,gap=0,cut=-1,slack=-1,gain=0,last=0,chosen=0;
    double time=0;
    std::string seed;
};
int choose(const Features& x,int mode){
    if(mode==1 && x.last==0 && x.gap>20)return 1;
    return 0;
}
Outcome rev8(const Board& b,const Heuristic& h,Time end,Trace& trace,int mode,Features& x){
    Outcome out;out.lower=h(b);BeamStats st;
    if(b==goal()){out.found=true;out.lower=0;trace.observe(trace.elapsed(),0);return out;}
    auto beam_end=std::min(end,trace.start+std::chrono::seconds(5));
    {
        LayerBeam beam(b,h,st,6),diverse(b,h,st,7);
        const std::array<size_t,4> widths{512,2048,8192,32768};
        int initial=0;
        for(unsigned i=0;Clock::now()<beam_end&&(!out.found||int(out.path.size())>out.lower);++i){
            // Preserve the same width-dependent seed and diversity when skipping a pass.
            unsigned stage=i;
            if(mode>=2 && i>=1)stage+=mode==2?1:2;
            size_t width=stage<4?widths[stage]:65536;


            int prev=out.path.size();
            auto deadline=beam_end;
            (stage%2?diverse:beam).pass(width,0x24c0ffeeULL+uint64_t(stage)*0x9e3779b97f4a7c15ULL,deadline,out.path,out.found,out.lower);
            if(out.found){
                trace.observe(trace.elapsed(),out.path.size());
                if(!initial)initial=out.path.size();
            }
            if(!x.n && (i>=2 || trace.elapsed()>=.8 || (out.found&&int(out.path.size())==out.lower))){
                if(!out.found){if(trace.elapsed()>=1.)break;continue;}
                x.seed=out.path;x.n=x.seed.size();x.gap=x.n-h(b);
                x.gain=initial-x.n;x.last=std::max(0,prev-x.n);
                auto cp=reverse_corner::first(b,x.seed);
                if(cp.found){x.cut=cp.cut;x.slack=x.n-x.cut-h(reverse_corner::normalize(cp.board).board);}
                x.time=trace.elapsed();x.chosen=choose(x,mode);
                if(x.chosen)break;
            }
        }
    }
    trace.pre_expanded=st.passes;trace.pre_length=st.improvements;out.expanded=st.expanded;out.peak=st.peak_records;
    mode=x.chosen;
    int inv=reverse_corner::lower(b,h);
    if(out.found&&int(out.path.size())>out.lower&&left(end)>.2){
        auto cp=reverse_corner::first(b,out.path);
        if(cp.found && mode!=1){
            auto rp=reverse_corner::normalize(cp.board);
            auto witness=reverse_corner::to_reverse(out.path.substr(cp.cut),rp.rotation);
            auto o=warm_config(std::min(mode==3?1.6:8.,left(end)),witness);
            auto stamp=trace.elapsed();auto r=solve(rp.board,h,o);
            if(!r.found||r.path.size()>witness.size())throw std::logic_error("lost reverse incumbent");
            auto candidate=out.path.substr(0,cp.cut)+reverse_corner::from_reverse(r.path,rp.rotation);
            if(!replay(b,candidate))throw std::logic_error("bad reverse witness");
            for(auto [t,len]:r.incumbent.events)trace.observe(stamp+t,len+cp.cut);
            trace.split=trace.elapsed();trace.observe(trace.elapsed(),candidate.size());out.path=std::move(candidate);
            if(cp.cut==0)out.lower=std::max(out.lower,r.lower);
            out.expanded+=r.expanded;out.peak=std::max(out.peak,r.peak_nodes);
        }
    }
    if(!out.found||int(out.path.size())>out.lower)merge_forward(out,b,h,end,trace);
    out.lower=std::max(out.lower,inv);
    if(out.found&&out.lower>int(out.path.size()))throw std::logic_error("invalid Rev8 bound");
    return out;
}
void trial(const Case& c,const Heuristic& h,int cpu,int mode,int budget,int shard){
    const char* names[]={"orig","complete","skip2","skip8"};
    pin_to(cpu);
    Trace tr;tr.end=tr.start+std::chrono::milliseconds(4700);
    Features x;auto a=rev8(c.b,h,tr.end,tr,mode,x);
    std::string first=x.seed,second=std::to_string(tr.split);
    int windows=tr.pre_expanded,win=tr.pre_length;
    double elapsed=tr.elapsed();
    if((a.found&&(!replay(c.b,a.path)||int(a.path.size())<c.known))||(c.known>=0&&a.lower>c.known)||!a.found||!replay(c.b,x.seed))
        throw std::logic_error("invalid result");
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    std::ofstream f("results/"+std::to_string(budget)+"_"+std::to_string(shard)+"_"+names[mode]+"_"+std::to_string(0)+".csv",std::ios::app);
    f.exceptions(std::ios::badbit|std::ios::failbit);
    f<<c.id<<','<<budget<<','<<names[mode]<<','<<cpu<<','<<std::fixed<<std::setprecision(6)<<elapsed<<','<<c.known<<','<<a.found<<','<<a.path.size()<<','<<a.lower<<','<<a.expanded<<','<<u.ru_maxrss<<','<<windows<<','<<win<<','<<first<<','<<second<<','<<a.path<<','<<x.time<<','<<x.gap<<','<<x.cut<<','<<x.slack<<','<<x.gain<<','<<x.last<<','<<x.chosen<<'\n';
    f.close();
}
int main(int argc,char**argv){try{
    if(argc!=5)return 1;
    int shard=std::stoi(argv[3]),budget=std::stoi(argv[4]);
    cpu_set_t allowed;CPU_ZERO(&allowed);
    if(sched_getaffinity(0,sizeof(allowed),&allowed))return 2;
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(cpus.size()<4)return 3;
    auto all=read_cases(argv[2]);std::vector<Case> cases;
    for(int i=shard;i<int(all.size());i+=16)cases.push_back(all[i]);
    if(cases.size()!=31)return 4;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    int count=4;
    for(size_t i=0;i<cases.size();i+=4/count){
        int started=0;
        for(int j=0;j<4&&i+j/count<cases.size();j++){
            auto pid=fork();if(pid<0)return 5;
            if(pid==0){
                trial(cases[i+j/count],h,cpus[(i+shard+j)%4],j%count,budget,shard);
                _exit(0);
            }
            started++;
        }
        int bad=0;for(int k=0;k<started;k++){int w;if(wait(&w)<0||w)bad++;}
        if(bad)return 6;
        std::cerr<<budget<<"s batch "<<i<<" passed\n";
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 7;}}
