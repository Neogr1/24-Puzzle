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
    size_t feature_checks=0;IncrementalHeuristic inc(h);
    for(auto [b,d]:q){(void)d;inc.reset(b);int z=blank(b),misplaced=0;for(int i=0;i<N;++i)misplaced+=b[i]!=BLANK&&b[i]!=i;
        for(int m=0;m<4;++m){int a=neighbor(z,m);if(a<0)continue;int tile=b[a];auto child=b;std::swap(child[z],child[a]);int lc=0,hh=inc.after(child,tile,a,z,&lc),md0=inc.child_md(tile,a,z),mis=misplaced+int(tile==a)-int(tile==z),refmis=0;
            for(int i=0;i<N;++i)refmis+=child[i]!=BLANK&&child[i]!=i;
            if(hh!=h(child)||lc!=line_conflict(child)||md0!=manhattan(child)||mis!=refmis||beam_rank(md0,lc,hh,mis,a)!=beam_rank(manhattan(child),line_conflict(child),h(child),refmis,blank(child)))throw std::logic_error("rank feature audit");
            RankedBeamNode n(pack(child),123,unsigned(hh),unsigned(a),unsigned(m),beam_rank(md0,lc,hh,mis,a));if(n.key!=pack(child)||n.parent!=123||n.h()!=unsigned(hh)||n.z()!=unsigned(a)||n.move()!=unsigned(m)||n.rank()!=beam_rank(md0,lc,hh,mis,a))throw std::logic_error("rank record audit");++feature_checks;}}
    std::cout<<"PASS "<<feature_checks<<" incremental rank features and packed records\n";
    // Check precomputed tile contributions against explicit 11-feature evaluation.
    uint64_t checks=0;
    auto verify=[&](const Board& b,int md0,int lc,int hh,double sum){
        int f[7]{};
        for(int p=0;p<N;++p){int t=b[p];if(t==BLANK)continue;
            int dr=std::abs(t/5-p/5),dc=std::abs(t%5-p%5),d=dr+dc;
            f[0]+=d!=0;f[1]+=dr!=0;f[2]+=dc!=0;f[3]+=(dr!=0&&dc!=0);f[4]+=d>=3;f[5]+=d>=5;f[6]+=d==1;}
        const auto& w=rank_v2_weights;
        double ref=std::max(0.,w[0]+w[1]*md0+w[2]*lc+w[3]*hh+w[4]*f[0]+w[5]*md(blank(b),BLANK)+w[6]*f[1]+w[7]*f[2]+w[8]*f[3]+w[9]*f[4]+w[10]*f[5]+w[11]*f[6]);
        double actual=rank_v2_score(sum,md0,lc,hh,blank(b));
        if(std::abs(ref-actual)>1e-10||rank_v2_quantize(ref)!=rank_v2_quantize(actual))throw std::logic_error("rank v2 feature mismatch");
        ++checks;
    };
    auto audit_board=[&](const Board& b){
        double sum=rank_v2_sum(b);int z=blank(b);
        verify(b,manhattan(b),line_conflict(b),h(b),sum);inc.reset(b);
        for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;int tile=b[p];auto c=b;std::swap(c[p],c[z]);int lc=0,hh=inc.after(c,tile,p,z,&lc);
            verify(c,inc.child_md(tile,p,z),lc,hh,sum+rank_v2_tiles[tile][z]-rank_v2_tiles[tile][p]);}
    };
    for(auto [b,d]:q){(void)d;audit_board(b);}
    uint64_t rng=0x24c0ffee;auto random=goal();
    for(int i=0;i<10000;++i){for(int p=N-1;p>0;--p){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;std::swap(random[p],random[rng%unsigned(p+1)]);}audit_board(random);}
    std::cout<<"PASS "<<checks<<" rank v2 explicit/delta evaluations\n";
    size_t checked=0;for(size_t i=0;i<q.size();i+=17){auto [b,d]=q[i];BeamStats st;LayerBeam beam(b,h,st);std::string p;bool found=false;
        beam.pass(512,1,Clock::now()+std::chrono::seconds(2),p,found,h(b));
        if(!found||int(p.size())!=d||!replay(b,p)||st.legal!=st.inverse+st.duplicate+st.bound+st.enqueued)throw std::logic_error("beam exact audit");
        for(unsigned mode:{1u,2u,3u}){BeamStats ts;LayerBeam ranked(b,h,ts,mode);std::string p2;bool found2=false;ranked.pass(512,1,Clock::now()+std::chrono::seconds(2),p2,found2,h(b));if(!found2||int(p2.size())!=d||!replay(b,p2)||ts.rank_evaluations!=ts.enqueued||(mode!=2&&ts.rank_higher_kept))throw std::logic_error("ranked beam audit");}
        ++checked;}
    // Seed safety: an already optimal one-move path must be returned, a non-solution rejected.
    auto b=goal();std::swap(b[23],b[24]);Options o;o.seconds=.1;o.nodes=1000;
    o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;o.packed_index=2;o.packed_reclaim_percent=20;
    const std::string good="R",bad="L";auto seeded=solve(b,h,o,&good);
    if(!seeded.found||!seeded.optimal||seeded.path!=good)throw std::logic_error("seed audit");
    bool rejected=false;try{solve(b,h,o,&bad);}catch(const std::invalid_argument&){rejected=true;}
    if(!rejected)throw std::logic_error("invalid seed accepted");
    std::cout<<"PASS "<<checked<<" exact sampled states, BFS "<<q.size()<<", seed validation\n";
}
void run(const Case& c,const Heuristic& h,const std::string& mode){
    const auto start=Clock::now(),deadline=start+std::chrono::seconds(5);
    Result r;r.lower=h(c.b);BeamStats st;
    const bool hybrid=mode!="rankv2";
    const auto beam_end=hybrid?start+std::chrono::milliseconds(mode=="seed150"?150:500):deadline;
    {
        LayerBeam beam(c.b,h,st,3);
        const std::array<size_t,4> widths{512,2048,8192,32768};
        for(unsigned i=0;Clock::now()<beam_end&&(!r.found||int(r.path.size())>r.lower);++i)
            beam.pass(widths[std::min<size_t>(i,3)],0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL,beam_end,r.path,r.found,r.lower);
    }
    const double seed_seconds=std::chrono::duration<double>(Clock::now()-start).count();
    const int seed_length=hybrid&&r.found?int(r.path.size()):-1;
    const std::string seed_path=r.path;
    uint64_t astar_exp=0;
    if(hybrid&&(!r.found||int(r.path.size())>r.lower)){
        double remain=std::chrono::duration<double>(deadline-Clock::now()).count();
        if(remain>.01){
            Options o;o.seconds=remain;o.nodes=32000000;
            o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
            o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;
            // Cutoff remains relative to the entire search, not two extra seconds.
            o.post_weight_until=std::max(.001,2.-seed_seconds);o.branch_stats=true;
            if(o.post_weight_until>=remain){o.post_weight=0;o.post_weight_until=0;}
            r=solve(c.b,h,o,seed_length>=0?&seed_path:nullptr);astar_exp=r.expanded;
            if(seed_length>=0&&(!r.found||int(r.path.size())>seed_length))throw std::logic_error("lost seed");
        }
    }
    r.seconds=std::chrono::duration<double>(Clock::now()-start).count();r.optimal=r.found&&int(r.path.size())==r.lower;
    r.expanded=astar_exp+st.expanded;
    if(st.legal!=st.inverse+st.duplicate+st.bound+st.enqueued||st.rank_evaluations!=st.enqueued||st.rank_higher_kept)throw std::logic_error("beam accounting");
    if(r.found&&(!replay(c.b,r.path)||int(r.path.size())<r.lower||(c.known>=0&&int(r.path.size())<c.known)))throw std::logic_error("invalid result");
    std::cout<<c.id<<','<<r.found<<','<<r.optimal<<','<<r.lower<<','<<(r.found?int(r.path.size()):-1)<<','<<r.expanded<<','<<std::fixed<<std::setprecision(9)<<r.seconds<<','<<std::max(r.peak_nodes,st.peak_records)<<','<<r.path<<',';
    for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(c.b[i]);
    std::cout<<','<<c.known<<','<<seed_length<<','<<(hybrid?seed_seconds:0.)<<','<<(hybrid?seed_path:"")<<','<<astar_exp<<','<<st.expanded<<','<<st.legal<<','<<st.inverse<<','<<st.duplicate<<','<<st.bound<<','<<st.enqueued<<','<<st.dropped<<','<<st.passes<<','<<st.layers<<','<<st.improvements<<','<<st.peak_records<<','<<st.rank_evaluations<<','<<st.rank_truncations<<','<<st.rank_higher_kept<<'\n';
}
int main(int argc,char** argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=6)throw std::invalid_argument("usage: layer_beam DB CORPUS beam|hybrid offset count");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    std::string mode=argv[3];if(mode!="rankv2"&&mode!="seed150"&&mode!="seed500")throw std::invalid_argument("mode");
    auto cases=read(argv[2]);size_t start=std::stoul(argv[4]),n=std::stoul(argv[5]);if(start>cases.size()||n>cases.size()-start)throw std::invalid_argument("range");
    std::cout<<"case,found,optimal,lower,length,expanded,seconds,peak_nodes,path,board,known_optimal,seed_length,seed_seconds,seed_path,astar_expanded,beam_expanded,beam_legal,beam_inverse,beam_duplicate,beam_bound,beam_enqueued,beam_dropped,beam_passes,beam_layers,beam_improvements,beam_peak_records,rank_evaluations,rank_truncations,rank_higher_kept\n";
    for(size_t i=start;i<start+n;++i)run(cases[i],h,mode);
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
