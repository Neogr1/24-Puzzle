#include "search.hpp"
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
struct Trace{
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
    auto o=warm_config(sec,out.path);double stamp=trace.elapsed();auto r=solve(b,h,o);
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
template<class D>void polish(Outcome& out,const Board& b,D& d,Time end,Trace& trace){
    using S=typename D::Status;
    while(out.found&&int(out.path.size())>out.lower&&Clock::now()<end){
        int target=int(out.path.size())-2;
        if(target<out.lower){out.lower=out.path.size();break;}
        auto s=d.run(target,end);
        if(s==S::deadline)break;
        if(s==S::exhausted){out.lower=out.path.size();break;}
        if(!replay(b,d.path())||int(d.path().size())>target)throw std::logic_error("invalid cold polish");
        out.path=d.path();trace.observe(trace.elapsed(),out.path.size());
    }
    out.expanded+=d.expanded();out.peak=std::max(out.peak,d.records());
}
void run(const Case& c,const Heuristic& h,const std::string& mode,double budget,const std::string& output){
    Trace trace;auto end=trace.start+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(budget));
    auto seed_end=mode=="rev8long"?end:std::min(end,trace.start+std::chrono::seconds(mode=="rev8edge60"?60:30));
    auto out=rev8(c.b,h,seed_end,trace);
    int stage_length=out.found?int(out.path.size()):-1;double stage_elapsed=trace.elapsed();
    if(mode!="rev8long"&&(!out.found||int(out.path.size())>out.lower)&&left(end)>.1){
        if(!out.found)merge_forward(out,c.b,h,end,trace);
        else if(mode=="rev8dfs"){BoundedPolisher d(c.b,h,32000000,1u<<23);polish(out,c.b,d,end,trace);}
        else if(mode=="rev8edge"||mode=="rev8edge60"){EdgeExhaustionDFS d(c.b,h,1u<<23);polish(out,c.b,d,end,trace);}
        else throw std::logic_error("bad mode");
    }
    if(out.found&&(!replay(c.b,out.path)||out.lower>int(out.path.size())||(c.known>=0&&int(out.path.size())<c.known)))throw std::logic_error("bad final path");
    if(c.known>=0&&out.lower>c.known)throw std::logic_error("bad final lower");
    struct rusage usage{};getrusage(RUSAGE_SELF,&usage);
    std::ofstream f(output);if(!f)throw std::runtime_error("output");
    f<<"case,mode,budget,elapsed,reference,found,length,lower,certified,expanded,peak_nodes,path,events,peak_rss_kib,stage_length,stage_elapsed\n";
    f<<c.id<<','<<mode<<','<<budget<<','<<std::fixed<<std::setprecision(6)<<trace.elapsed()<<','<<c.known<<','<<out.found<<','<<(out.found?int(out.path.size()):-1)<<','<<out.lower<<','<<(out.found&&int(out.path.size())==out.lower)<<','<<out.expanded<<','<<out.peak<<','<<out.path<<',';
    for(auto [t,len]:trace.events)f<<t<<':'<<len<<';';
    f<<','<<usage.ru_maxrss<<','<<stage_length<<','<<stage_elapsed<<'\n';
}
int main(int argc,char**argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){
        Heuristic h;h.fast_lines=true;
        std::vector<Board> sample{goal()};Board b=goal();int z=blank(b);
        for(int m:{0,2,0,2,1,3}){int p=neighbor(z,m);if(p<0)throw std::logic_error("bad audit step");std::swap(b[z],b[p]);z=p;sample.push_back(b);}
        for(auto& x:sample){Trace t;auto r=rev8(x,h,t.start+std::chrono::seconds(1),t);if(!r.found||!replay(x,r.path)||r.lower!=int(r.path.size()))throw std::logic_error("cold audit");}
        test_edge_exhaustion();std::cout<<"PASS cold Rev8 stage and replay audit\n";return 0;
    }
    if(argc!=6)throw std::invalid_argument("db corpus budget case mode");
    double budget=std::stod(argv[3]);if(!std::isfinite(budget)||budget<=0)throw std::logic_error("bad budget");int id=std::stoi(argv[4]);std::string mode=argv[5];
    if(mode!="rev8long"&&mode!="rev8dfs"&&mode!="rev8edge"&&mode!="rev8edge60")throw std::logic_error("bad mode");
    auto cases=read_cases(argv[2]);auto c=std::find_if(cases.begin(),cases.end(),[&](const auto& v){return v.id==id;});if(c==cases.end())throw std::logic_error("bad case id");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    run(*c,h,mode,budget,"results/"+std::to_string(id)+"_"+mode+"_"+argv[3]+".csv");
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
