#include "search.hpp"
#include "reverse_corner.hpp"
#include "edge_exhaustion.hpp"
#include "root_bounded_dfs.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <sys/wait.h>
#include <sys/resource.h>
#include <unistd.h>
#include <sched.h>
using namespace p24;
struct Case { int id,ref; Board b; std::string path; };
std::vector<Case> read_cases(const char* file) {
    std::ifstream f(file); if(!f)throw std::runtime_error("missing seed corpus");
    std::vector<Case> out; std::string line;
    while(std::getline(f,line)){
        std::istringstream s(line); Case c{}; int t;
        if(!(s>>c.id>>c.ref))throw std::logic_error("bad row");
        for(auto& v:c.b){if(!(s>>t)||t<0||t>=N)throw std::logic_error("bad tile");v=t;}
        if(!(s>>c.path)||!solvable(c.b)||!replay(c.b,c.path))throw std::logic_error("bad seed");
        out.push_back(c);
    }
    return out;
}
Options config(double seconds, const std::string& path, const std::string& mode){
    Options o; o.seconds=seconds;o.nodes=32000000;
    o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
    o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;o.post_weight_until=std::min(2.,seconds*.4);o.branch_stats=true;o.initial_path=path;
    if(mode=="potential"||mode=="plain"){o.packed_reclaim_percent=0;o.packed_reclaim_single_pass=false;o.post_weight=0;o.post_weight_until=0;}
    if(mode=="potential")o.grouped_potential_mode=1;
    if(mode=="wide"){o.wide_records=true;o.nodes=48000000;}
    return o;
}
void run(const Case& c,const Heuristic& h,const std::string& mode,double budget,const std::string& output){
    auto t=Clock::now(),end=t+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(budget));
    auto elapsed=[&]{return std::chrono::duration<double>(Clock::now()-t).count();};
    auto path=c.path; int lower=std::max(h(c.b),reverse_corner::lower(c.b,h));
    uint64_t expanded=0,reclaims=0,restarts=0,cache_hits=0,full_hits=0,cache_writes=0,cache_replacements=0,heuristic_evals=0;size_t peak=0,cut=0;
    std::vector<std::pair<double,int>> events{{0,int(path.size())}};
    std::vector<std::string> phases;
    auto observe=[&](double sec,int len){
        if(len<events.back().second)events.emplace_back(sec,len);
    };
    auto phase=[&](std::string arm,double seconds){
        if(seconds<=.025)return;
        auto b=c.b;auto witness=path;size_t k=0;unsigned rot=0;
        if(arm=="reverse"){
            auto cp=reverse_corner::first(b,witness,mode=="cycle"?12:witness.size());
            if(!cp.found){arm="potential";}else{
                auto rp=reverse_corner::normalize(cp.board);k=cp.cut;rot=rp.rotation;b=rp.board;
                witness=reverse_corner::to_reverse(path.substr(k),rot);
            }
        }
        cut=k;double stamp=elapsed();
        seconds=std::min(seconds,budget-stamp);if(seconds<=.025)return;
        auto o=config(seconds,witness,arm);auto r=solve(b,h,o);
        auto candidate=arm=="reverse"?path.substr(0,k)+reverse_corner::from_reverse(r.path,rot):r.path;
        if(!r.found||!replay(c.b,candidate)||candidate.size()>path.size())throw std::logic_error("invalid phase result");
        for(auto [sec,len]:r.incumbent.events)observe(stamp+sec,len+int(k));
        observe(elapsed(),candidate.size());path=std::move(candidate);
        if(k==0)lower=std::max(lower,r.lower);
        if(lower>int(path.size()))throw std::logic_error("invalid lower");
        expanded+=r.expanded;peak=std::max(peak,r.peak_nodes);reclaims+=r.reclaims;restarts+=r.restarts;
        phases.push_back(arm+":"+std::to_string(k)+":"+std::to_string(elapsed()));
    };
    if(mode=="dfs"||mode=="dfs8m"||mode=="edge1m"||mode=="edge8m"||mode=="root8m"){
        auto polish=[&](auto& d){
            using D=std::remove_reference_t<decltype(d)>;
            while(Clock::now()<end&&int(path.size())>lower){
                int target=int(path.size())-2;
                if(target<lower){lower=path.size();break;}
                auto status=d.run(target,end);
                if(status==D::Status::deadline)break;
                if(status==D::Status::exhausted){lower=path.size();break;}
                path=d.path();observe(elapsed(),path.size());
            }
            expanded=d.expanded();peak=d.records();cache_hits=d.hits();heuristic_evals=d.evaluations();
            if constexpr (std::is_same_v<D,EdgeExhaustionDFS>){
                full_hits=d.full_cache_hits();cache_writes=d.writes();cache_replacements=d.replacements();
            }
        };
        if(mode=="root8m"){RootBoundedDFS d(c.b,h,1u<<23);polish(d);}else if(mode=="dfs"||mode=="dfs8m"){
            BoundedPolisher d(c.b,h,32000000,mode=="dfs8m"?(1u<<23):(1u<<20));polish(d);
        }else{
            EdgeExhaustionDFS d(c.b,h,mode=="edge8m"?(1u<<23):(1u<<20));polish(d);
        }
        phases.push_back(mode+":"+std::to_string(elapsed()));
    }else if(mode=="cycle"){
        const std::array<std::string,3> order{"forward","reverse","potential"};
        for(int i=0;Clock::now()<end&&int(path.size())>lower;++i){
            double remaining=budget-elapsed();if(remaining<.025)break;
            phase(order[i%3],std::min(60.,remaining));
        }
    }else phase(mode,budget);
    if(!replay(c.b,path)||path.size()>c.path.size()||(c.ref>=0&&int(path.size())<c.ref)||lower>int(path.size())||(c.ref>=0&&lower>c.ref))throw std::logic_error("invalid final result");
    struct rusage usage{};getrusage(RUSAGE_SELF,&usage);
    std::ofstream f(output);if(!f)throw std::runtime_error("output");
    f<<"case,mode,budget,elapsed,reference,seed,length,lower,certified,expanded,peak_nodes,reclaims,restarts,cut,path,events,peak_rss_kib,phases,cache_hits,full_cache_hits,cache_writes,cache_replacements,heuristic_evals\n";
    f<<c.id<<','<<mode<<','<<budget<<','<<std::fixed<<std::setprecision(6)<<elapsed()<<','<<c.ref<<','<<c.path.size()<<','<<path.size()<<','<<lower<<','<<(lower==int(path.size()))<<','<<expanded<<','<<peak<<','<<reclaims<<','<<restarts<<','<<cut<<','<<path<<',';
    for(auto [sec,len]:events)f<<sec<<':'<<len<<';';
    f<<','<<usage.ru_maxrss<<',';for(auto& p:phases)f<<p<<';';
    f<<','<<cache_hits<<','<<full_hits<<','<<cache_writes<<','<<cache_replacements<<','<<heuristic_evals<<'\n';
}
int main(int argc,char**argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){test_bounded_polisher();test_edge_exhaustion();return 0;}
    if(argc<5)throw std::invalid_argument("db corpus budget case:mode ...");
    auto rows=read_cases(argv[2]);double budget=std::stod(argv[3]);
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    std::cerr<<"PDB ready; starting "<<argc-4<<" tasks"<<std::endl;
    std::vector<pid_t> children;
    cpu_set_t avail;CPU_ZERO(&avail);sched_getaffinity(0,sizeof(avail),&avail);
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&avail))cpus.push_back(i);
    for(int i=4;i<argc;i++){
        std::string task=argv[i];auto pos=task.find(':');int id=std::stoi(task.substr(0,pos));auto mode=task.substr(pos+1);
        if(mode!="forward"&&mode!="reverse"&&mode!="potential"&&mode!="plain"&&mode!="cycle"&&mode!="dfs"&&mode!="wide"&&mode!="dfs8m"&&mode!="edge1m"&&mode!="edge8m"&&mode!="root8m")throw std::logic_error("bad mode");
        auto c=std::find_if(rows.begin(),rows.end(),[&](const auto& c){return c.id==id;});if(c==rows.end())throw std::logic_error("bad id");
        auto pid=fork();if(pid<0)throw std::runtime_error("fork");
        if(pid==0){try{
            if(size_t(i-4)<cpus.size()){cpu_set_t set;CPU_ZERO(&set);CPU_SET(cpus[i-4],&set);sched_setaffinity(0,sizeof(set),&set);}
            run(*c,h,mode,budget,"verify/"+std::to_string(id)+"_"+mode+"_"+argv[3]+".csv"); _exit(0);
        }catch(const std::exception&e){std::cerr<<task<<": "<<e.what()<<std::endl;_exit(1);}}
        children.push_back(pid);
    }
    int failure=0;for(auto pid:children){int status=0;waitpid(pid,&status,0);if(!WIFEXITED(status)||WEXITSTATUS(status)!=0){std::cerr<<"task failed pid="<<pid<<" status="<<status<<std::endl;failure=1;}}
    return failure;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
