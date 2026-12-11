#include "search.hpp"
#include "layer_beam.hpp"
#include "prefix_beam.hpp"
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace p24;
struct Case{int id,known;Board b;};
std::vector<Case> read(const char* path){
    std::ifstream f(path);if(!f)throw std::runtime_error("missing corpus");std::string l;std::vector<Case> rows;
    while(std::getline(f,l)){if(l.empty()||l[0]=='#')continue;std::istringstream s(l);Case c{};
        if(!(s>>c.id>>c.known))throw std::logic_error("bad case");
        for(auto& t:c.b){int a;if(!(s>>a)||a<0||a>=N)throw std::logic_error("bad tile");t=uint8_t(a);}
        if(!solvable(c.b))throw std::logic_error("invalid board");rows.push_back(c);}
    return rows;
}
void audit(){
    Heuristic h;h.fast_lines=true;
    std::vector<std::pair<Board,int>> q{{goal(),0}};std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    for(size_t i=0;i<q.size();++i){auto [b,d]=q[i];if(d==8)continue;int z=blank(b);
        for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;auto c=b;std::swap(c[z],c[p]);if(seen.emplace(pack(c),d+1).second)q.emplace_back(c,d+1);}}
    size_t feature_checks=0;IncrementalHeuristic inc(h);
    for(auto [b,d]:q){(void)d;inc.reset(b);int z=blank(b),misplaced=0;for(int i=0;i<N;++i)misplaced+=b[i]!=BLANK&&b[i]!=i;
        for(int m=0;m<4;++m){int a=neighbor(z,m);if(a<0)continue;int tile=b[a];auto child=b;std::swap(child[z],child[a]);int lc=0,hh=inc.after(child,tile,a,z,&lc),md0=inc.child_md(tile,a,z),mis=misplaced+int(tile==a)-int(tile==z),refmis=0;
            for(int i=0;i<N;++i)refmis+=child[i]!=BLANK&&child[i]!=i;
            if(hh!=h(child)||lc!=line_conflict(child)||md0!=manhattan(child)||mis!=refmis||beam_rank(md0,lc,hh,mis,a)!=beam_rank(manhattan(child),line_conflict(child),h(child),refmis,blank(child)))throw std::logic_error("rank feature audit");
            RankedBeamNode n(pack(child),123,unsigned(hh),unsigned(a),unsigned(m),beam_rank(md0,lc,hh,mis,a));if(n.key!=pack(child)||n.parent!=123||n.h()!=unsigned(hh)||n.z()!=unsigned(a)||n.move()!=unsigned(m)||n.rank()!=beam_rank(md0,lc,hh,mis,a))throw std::logic_error("rank record audit");++feature_checks;}}
    std::cout<<"PASS "<<feature_checks<<" incremental rank features and packed records\n";
    size_t checked=0;for(size_t i=0;i<q.size();i+=17){auto [b,d]=q[i];BeamStats st;LayerBeam beam(b,h,st);std::string p;bool found=false;
        beam.pass(512,1,Clock::now()+std::chrono::seconds(2),p,found,h(b));
        if(!found||int(p.size())!=d||!replay(b,p)||st.legal!=st.inverse+st.duplicate+st.bound+st.enqueued+st.id_gate_pruned)throw std::logic_error("beam exact audit");
        for(unsigned mode:{1u,2u}){BeamStats ts;LayerBeam ranked(b,h,ts,mode);std::string p2;bool found2=false;ranked.pass(512,1,Clock::now()+std::chrono::seconds(2),p2,found2,h(b));if(!found2||int(p2.size())!=d||!replay(b,p2)||ts.rank_evaluations!=ts.enqueued||(mode==1&&ts.rank_higher_kept))throw std::logic_error("ranked beam audit");}
        ++checked;}
    std::cout<<"PASS "<<checked<<" exact sampled states, BFS "<<q.size()<<'\n';
}
void run(const Case& c,const Heuristic& h,const std::string& mode){
    auto start=Clock::now(),deadline=start+std::chrono::seconds(5);
    Result r;r.lower=h(c.b);BeamStats st;PrefixStats ps;
    if(mode=="hybrid"){
        Options o;o.seconds=1.;o.nodes=32000000;o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
        o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;o.post_weight_until=.4;o.branch_stats=true;
        r=solve(c.b,h,o);
    }
    const int seed_length=r.found?int(r.path.size()):-1;const double seed_seconds=r.seconds;const uint64_t seed_exp=r.expanded;
    LayerBeam beam(c.b,h,st,mode=="ranktie"||mode=="idfixed"||mode=="idadaptive"?1:mode=="rankglobal"?2:0,mode=="idfixed"?1:mode=="idadaptive"?2:0);
    const std::array<size_t,4> widths{512,2048,8192,32768};
    if(mode=="prefixfixed"||mode=="prefixadaptive")prefix_portfolio(c.b,h,mode=="prefixadaptive",deadline,r.path,r.found,r.lower,st,ps);
    else for(unsigned i=0;Clock::now()<deadline&&(!r.found||int(r.path.size())>r.lower);++i){
        size_t width=widths[std::min<size_t>(i,widths.size()-1)];
        beam.pass(width,0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL,deadline,r.path,r.found,r.lower);
    }
    r.seconds=std::chrono::duration<double>(Clock::now()-start).count();r.optimal=r.found&&int(r.path.size())==r.lower;r.expanded=seed_exp+st.expanded;
    if(st.legal!=st.inverse+st.duplicate+st.bound+st.enqueued+st.id_gate_pruned+ps.tight_pruned||st.id_gate_pruned>st.id_gate_checks||st.id_gate_passes>st.passes)throw std::logic_error("branch accounting");
    if(r.found&&(!replay(c.b,r.path)||int(r.path.size())<r.lower||(c.known>=0&&int(r.path.size())<c.known)))throw std::logic_error("invalid result");
    std::cout<<c.id<<','<<r.found<<','<<r.optimal<<','<<r.lower<<','<<(r.found?int(r.path.size()):-1)<<','<<r.expanded<<','<<std::fixed<<std::setprecision(6)<<r.seconds<<','<<std::max(r.peak_nodes,st.peak_records)<<','<<r.path<<',';
    for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(c.b[i]);
    std::cout<<','<<c.known<<','<<seed_length<<','<<seed_seconds<<','<<seed_exp<<','<<st.expanded<<','<<st.legal<<','<<st.inverse<<','<<st.duplicate<<','<<st.bound<<','<<st.enqueued<<','<<st.dropped<<','<<st.passes<<','<<st.layers<<','<<st.improvements<<','<<st.peak_records<<','<<st.rank_evaluations<<','<<st.rank_truncations<<','<<st.rank_higher_kept<<','<<st.id_gate_passes<<','<<st.id_gate_checks<<','<<st.id_gate_pruned<<','<<ps.layers<<','<<ps.switches<<','<<ps.weight_updates<<','<<ps.cut_updates<<','<<ps.target_updates<<','<<ps.restarts<<','<<ps.root_layers<<','<<ps.prefix_layers<<','<<ps.prefix_improvements<<','<<ps.tight_pruned<<'\n';
}
int main(int argc,char** argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=6)throw std::invalid_argument("usage: layer_beam DB CORPUS beam|hybrid offset count");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    std::string mode=argv[3];if(mode!="beam"&&mode!="hybrid"&&mode!="ranktie"&&mode!="rankglobal"&&mode!="idfixed"&&mode!="idadaptive"&&mode!="prefixfixed"&&mode!="prefixadaptive")throw std::invalid_argument("mode");
    auto cases=read(argv[2]);size_t start=std::stoul(argv[4]),n=std::stoul(argv[5]);if(start>cases.size()||n>cases.size()-start)throw std::invalid_argument("range");
    std::cout<<"case,found,optimal,lower,length,expanded,seconds,peak_nodes,path,board,known_optimal,seed_length,seed_seconds,seed_expanded,beam_expanded,beam_legal,beam_inverse,beam_duplicate,beam_bound,beam_enqueued,beam_dropped,beam_passes,beam_layers,beam_improvements,beam_peak_records,rank_evaluations,rank_truncations,rank_higher_kept,id_gate_passes,id_gate_checks,id_gate_pruned,prefix_layers_total,prefix_switches,prefix_weight_updates,prefix_cut_updates,prefix_target_updates,prefix_restarts,prefix_root_layers,prefix_sub_layers,prefix_improvements,prefix_tight_pruned\n";
    for(size_t i=start;i<start+n;++i)run(cases[i],h,mode);
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
