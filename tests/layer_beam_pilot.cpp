#include "search.hpp"
#include "layer_beam.hpp"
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
    size_t checked=0;for(size_t i=0;i<q.size();i+=17){auto [b,d]=q[i];BeamStats st;LayerBeam beam(b,h,st);std::string p;bool found=false;
        beam.pass(512,1,Clock::now()+std::chrono::seconds(2),p,found,h(b));
        if(!found||int(p.size())!=d||!replay(b,p)||st.legal!=st.inverse+st.duplicate+st.bound+st.enqueued)throw std::logic_error("beam exact audit");
        BeamStats ts;LayerBeam cached(b,h,ts,10);std::string cp;bool cf=false;
        cached.pass(512,1,Clock::now()+std::chrono::seconds(2),cp,cf,h(b));
        if(!cf||int(cp.size())!=d||!replay(b,cp)||ts.tt_stores!=ts.expanded||ts.tt_hits>ts.duplicate)throw std::logic_error("beam TT audit");
        ++checked;}
    std::cout<<"PASS "<<checked<<" exact sampled states, BFS "<<q.size()<<'\n';
}
void run(const Case& c,const Heuristic& h,const std::string& mode){
    auto start=Clock::now(),deadline=start+std::chrono::seconds(5);
    Result r;r.lower=h(c.b);BeamStats st;
    if(mode=="hybrid"){
        Options o;o.seconds=1.;o.nodes=32000000;o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
        o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;o.post_weight_until=.4;o.branch_stats=true;
        r=solve(c.b,h,o);
    }
    const int seed_length=r.found?int(r.path.size()):-1;const double seed_seconds=r.seconds;const uint64_t seed_exp=r.expanded;
    LayerBeam beam(c.b,h,st,(mode=="tt"||mode=="ttwide")?20:0);
    const std::array<size_t,4> widths=mode=="ttwide"?std::array<size_t,4>{8192,32768,65536,65536}:std::array<size_t,4>{512,2048,8192,32768};
    for(unsigned i=0;Clock::now()<deadline&&(!r.found||int(r.path.size())>r.lower);++i){
        size_t width=widths[std::min<size_t>(i,widths.size()-1)];
        beam.pass(width,0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL,deadline,r.path,r.found,r.lower);
    }
    r.seconds=std::chrono::duration<double>(Clock::now()-start).count();r.optimal=r.found&&int(r.path.size())==r.lower;r.expanded=seed_exp+st.expanded;
    if(st.legal!=st.inverse+st.duplicate+st.bound+st.enqueued)throw std::logic_error("branch accounting");
    if(r.found&&(!replay(c.b,r.path)||int(r.path.size())<r.lower||(c.known>=0&&int(r.path.size())<c.known)))throw std::logic_error("invalid result");
    std::cout<<c.id<<','<<r.found<<','<<r.optimal<<','<<r.lower<<','<<(r.found?int(r.path.size()):-1)<<','<<r.expanded<<','<<std::fixed<<std::setprecision(6)<<r.seconds<<','<<std::max(r.peak_nodes,st.peak_records)<<','<<r.path<<',';
    for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(c.b[i]);
    std::cout<<','<<c.known<<','<<seed_length<<','<<seed_seconds<<','<<seed_exp<<','<<st.expanded<<','<<st.legal<<','<<st.inverse<<','<<st.duplicate<<','<<st.bound<<','<<st.enqueued<<','<<st.dropped<<','<<st.passes<<','<<st.layers<<','<<st.improvements<<','<<st.peak_records<<','<<st.tt_hits<<','<<st.tt_stores<<','<<st.tt_replacements<<','<<st.tt_bytes<<'\n';
}
int main(int argc,char** argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=6)throw std::invalid_argument("usage: layer_beam DB CORPUS beam|hybrid offset count");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    std::string mode=argv[3];if(mode!="beam"&&mode!="hybrid"&&mode!="tt"&&mode!="ttwide")throw std::invalid_argument("mode");
    auto cases=read(argv[2]);size_t start=std::stoul(argv[4]),n=std::stoul(argv[5]);if(start>cases.size()||n>cases.size()-start)throw std::invalid_argument("range");
    std::cout<<"case,found,optimal,lower,length,expanded,seconds,peak_nodes,path,board,known_optimal,seed_length,seed_seconds,seed_expanded,beam_expanded,beam_legal,beam_inverse,beam_duplicate,beam_bound,beam_enqueued,beam_dropped,beam_passes,beam_layers,beam_improvements,beam_peak_records,beam_tt_hits,beam_tt_stores,beam_tt_replacements,beam_tt_bytes\n";
    for(size_t i=start;i<start+n;++i)run(cases[i],h,mode);
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
