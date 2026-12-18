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

    uint64_t turns=0;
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
Outcome rev8(const Board& b,const Heuristic& h,Time end,Trace& trace){
    Outcome out;out.lower=h(b);BeamStats st;
    if(b==goal()){out.found=true;out.lower=0;trace.observe(trace.elapsed(),0);return out;}
    auto beam_end=std::min(end,trace.start+std::chrono::seconds(5));
    {
        LayerBeam beam(b,h,st,6),diverse(b,h,st,7);
        const std::array<size_t,4> widths{512,2048,8192,32768};
        for(unsigned i=0;Clock::now()<beam_end&&(!out.found||int(out.path.size())>out.lower);++i){
            size_t width=i<4?widths[i]:65536;
            (i%2?diverse:beam).pass(width,0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL,beam_end,out.path,out.found,out.lower);
            if(out.found)trace.observe(trace.elapsed(),out.path.size());
        }
    }
    out.expanded=st.expanded;out.peak=st.peak_records;
    int inv=reverse_corner::lower(b,h);
    if(out.found&&int(out.path.size())>out.lower&&left(end)>.2){
        auto cp=reverse_corner::first(b,out.path);
        if(cp.found){
            auto rp=reverse_corner::normalize(cp.board);
            auto witness=reverse_corner::to_reverse(out.path.substr(cp.cut),rp.rotation);
            auto o=warm_config(std::min(8.,left(end)),witness);
            auto stamp=trace.elapsed();auto r=solve(rp.board,h,o);
            if(!r.found||r.path.size()>witness.size())throw std::logic_error("lost reverse incumbent");
            auto candidate=out.path.substr(0,cp.cut)+reverse_corner::from_reverse(r.path,rp.rotation);
            if(!replay(b,candidate))throw std::logic_error("bad reverse witness");
            for(auto [t,len]:r.incumbent.events)trace.observe(stamp+t,len+cp.cut);
            trace.observe(trace.elapsed(),candidate.size());out.path=std::move(candidate);
            if(cp.cut==0)out.lower=std::max(out.lower,r.lower);
            out.expanded+=r.expanded;out.peak=std::max(out.peak,r.peak_nodes);
        }
    }
    if(!out.found||int(out.path.size())>out.lower)merge_forward(out,b,h,end,trace);
    out.lower=std::max(out.lower,inv);
    if(out.found&&out.lower>int(out.path.size()))throw std::logic_error("invalid Rev8 bound");
    return out;
}
void polish(Outcome& out,const Board& b,const Heuristic& h,int mode,Trace& trace){
    using S=RootBoundedDFS::Status;
    bool initial=true;
    while(out.found&&int(out.path.size())>out.lower&&Clock::now()<trace.end){
        int target=int(out.path.size())-2;
        if(target<out.lower){out.lower=out.path.size();break;}
        auto attempt=[&](int order,int probe,uint64_t cap,int depth=4,int bits=2){
            RootBoundedDFS d(b,h,1u<<23,order);d.set_probe(probe,depth,bits);
            if(initial && probe==2 && depth==2 && mode!=3)
                d.slices(mode==0?8000000:4000000,mode==1?8:1);
            auto status=d.run(target,trace.end,cap);
            trace.turns+=d.slices_run();out.expanded+=d.expanded();out.peak=std::max(out.peak,d.records());
            if(status==S::found){
                if(!replay(b,d.path())||int(d.path().size())>target)throw std::logic_error("invalid witness");
                out.path=d.path();trace.observe(trace.elapsed(),out.path.size());
            }else if(status==S::exhausted)out.lower=out.path.size();
            return status;
        };
        auto status=S::deadline;

        if(initial){
            status=attempt(1,0,20000000);
            if(status==S::deadline&&Clock::now()<trace.end)
                status=attempt(0,0,40000000);
            if(status==S::deadline&&Clock::now()<trace.end)
                status=attempt(0,2,120000000,4,1);
            if(status==S::deadline&&Clock::now()<trace.end){
                status=attempt(0,2,UINT64_MAX,2,2);
            }
        }
        if(status==S::deadline&&Clock::now()<trace.end)
            status=attempt(0,0,UINT64_MAX);
        if(status!=S::found)break;
        initial=false;
    }
}
void output(const Case& c,const Trace& tr,const Outcome& out,const std::string& mode,int seconds,int cpu){
    if(!out.found||!replay(c.b,out.path)||out.lower>int(out.path.size())||
       (c.known>=0&&(int(out.path.size())<c.known||out.lower>c.known)))throw std::logic_error("bad final result");
    if(tr.split>=0&&(!replay(c.b,tr.witness)||out.lower<tr.pre_lower||int(out.path.size())>tr.pre_length))
        throw std::logic_error("bad split");
    auto name="results/"+std::to_string(c.id)+"_"+mode+"_"+std::to_string(seconds)+".csv";
    std::ofstream f(name);f.exceptions(std::ios::badbit|std::ios::failbit);
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    f<<"case,mode,budget,elapsed,reference,found,length,lower,certified,expanded,peak_nodes,path,events,peak_rss_kib,split_at,pre_length,pre_lower,pre_forward_expanded,pre_path,cpu,gate,turns\n";
    f<<c.id<<','<<mode<<','<<seconds<<','<<std::fixed<<std::setprecision(6)<<tr.elapsed()<<','<<c.known<<",1,"<<out.path.size()<<','<<out.lower<<','<<(int(out.path.size())==out.lower)<<','<<out.expanded<<','<<out.peak<<','<<out.path<<',';
    for(auto [t,len]:tr.events)f<<t<<':'<<len<<';';
    f<<','<<u.ru_maxrss<<','<<tr.split<<','<<tr.pre_length<<','<<tr.pre_lower<<','<<tr.pre_expanded<<','<<tr.witness<<','<<cpu<<','<<tr.threshold<<','<<tr.turns<<'\n';
    f.close();
}
#include <random>
using TrialSolver=RootBoundedDFS;
void configure(TrialSolver& d,int m){
    if(m==1)d.set_probe(2,4,2);
    if(m==2)d.set_probe(2,2,2);
    if(m==3)d.set_probe(4,4,2);
}
void audit(const Heuristic& h){
    std::mt19937 rng(241218);
    for(int i=0;i<120;i++){
        Board b=goal();int z=blank(b),prev=-1;
        for(int k=0;k<25+i%36;++k){
            int m,p;do{m=int(rng()%4);p=neighbor(z,m);}while(p<0||(prev>=0&&m==(prev^1)));
            std::swap(b[z],b[p]);z=p;prev=m;
        }
        int bound=h(b)+2*(i%4);
        BoundedPolisher ref(b,h,1u<<15);
        auto st=ref.run(bound,Clock::now()+std::chrono::seconds(3));
        if(st==BoundedPolisher::Status::deadline)throw std::logic_error("reference timeout");
        for(int m=0;m<4;m++){
            TrialSolver d(b,h,256);configure(d,m);d.slices(1+i%7,1+m);
            d.run(bound,Clock::now()+std::chrono::seconds(1),7);
            auto r=d.run(bound,Clock::now()+std::chrono::seconds(3));
            if(r==TrialSolver::Status::deadline||(r==TrialSolver::Status::found)!=(st==BoundedPolisher::Status::found))
                throw std::logic_error("reachability");
        }
    }
    std::cerr<<"480 reachability checks passed\n";
}
int main(int argc,char**argv){try{
    if(argc!=5&&argc!=7)throw std::invalid_argument("db corpus case budget [min_seconds gap]");
    int id=std::stoi(argv[3]),budget=std::stoi(argv[4]);
    if(budget<5||budget>1800)throw std::invalid_argument("budget");
    cpu_set_t allowed;CPU_ZERO(&allowed);
    if(sched_getaffinity(0,sizeof(allowed),&allowed))throw std::runtime_error("cpuset");
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;++i)if(CPU_ISSET(i,&allowed))cpus.push_back(i);
    if(cpus.size()<4)throw std::runtime_error("four usable CPUs required");
    std::rotate(cpus.begin(),cpus.begin()+id%cpus.size(),cpus.end());
    pin_to(cpus.front());
    auto cases=read_cases(argv[2]);auto it=std::find_if(cases.begin(),cases.end(),[&](const auto& v){return v.id==id;});
    if(it==cases.end())throw std::invalid_argument("id");
    const auto& c=*it;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    RootBoundedDFS(c.b,h,64).audit_walk(1000);
    audit(h);
    Trace tr;tr.end=tr.start+std::chrono::seconds(budget);
    if(argc==7){tr.min_time=std::stod(argv[5]);tr.threshold=std::stoi(argv[6]);}
    auto out=rev8(c.b,h,tr.end,tr);
    const char* names[]={"rr8","bias8","rr4","combo"};
    if(tr.split<0){
        for(auto name:names)output(c,tr,out,name,budget,cpus.front());
        return 0;
    }
    if(out.path!=tr.witness||out.lower<tr.pre_lower)throw std::logic_error("handoff mismatch");
    for(int m=0;m<4;m++){
        auto pid=fork();if(pid<0)return 4;if(pid)continue;
        pin_to(cpus[m]);polish(out,c.b,h,m,tr);
        output(c,tr,out,names[m],budget,cpus[m]);
        return 0;
    }
    int bad=0;for(int i=0;i<4;i++){int w;if(wait(&w)<0||w)bad=1;}return bad;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

