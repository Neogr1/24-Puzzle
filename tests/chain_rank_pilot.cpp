#include "search.hpp"
#include "layer_beam.hpp"
#include "reverse_corner.hpp"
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
    // Reference actual board swaps along simple paths, not static graph arcs.
    auto brute=[&](auto&& self,Board& b,int z,uint32_t seen,int left)->int{
        if(!left)return 0;
        int best=0;for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0||(seen&(1u<<p))||md(b[p],z)>=md(b[p],p))continue;
            std::swap(b[z],b[p]);best=std::max(best,1+self(self,b,p,seen|(1u<<p),left-1));std::swap(b[z],b[p]);}return best;
    };
    uint64_t chain_checks=0;
    auto chain_audit=[&](const Board& b){
        int z=blank(b),degree=0,edges=0;
        for(int p=0;p<N;++p)if(b[p]!=BLANK)for(int m=0;m<4;++m){int a=neighbor(p,m);if(a>=0&&md(b[p],a)<md(b[p],p)){++edges;degree+=a==z;}}
        auto c=b;if(degree!=downhill_degree(b,z)||brute(brute,c,z,1u<<z,4)!=downhill_path(b,z,1u<<z,4))throw std::logic_error("chain graph mismatch");
        int n=0;uint32_t seen=1u<<z;int at=z;
        for(;;){int next=-1;for(int m=0;m<4;++m){int a=neighbor(at,m);if(a>=0&&!(seen&(1u<<a))&&c[a]==at&&c[a]!=BLANK){next=a;break;}}if(next<0)break;std::swap(c[at],c[next]);at=next;seen|=1u<<at;++n;}
        if(n!=direct_chain(b,z))throw std::logic_error("direct chain mismatch");
        for(unsigned mode:{4u,5u}){
            double sum=chain_sum(b,mode),base=rank_v2_weights[0]+rank_v2_weights[1]*manhattan(b)+rank_v2_weights[2]*line_conflict(b)+rank_v2_weights[3]*h(b)+rank_v2_weights[5]*md(z,BLANK)+rank_v2_sum(b);
            double correction=mode==4?.3215694423077339-.22030419751472027*degree+.0008020125134103068*edges-.011193449045242576*n:.49426770838632905-.0730330678907805*degree-.0008372132082743262*edges+.0004227221284849833*n-.10601872597489809*downhill_path(b,z,1u<<z,4);
            if(std::abs(chain_score(b,z,sum,manhattan(b),line_conflict(b),h(b),mode)-std::max(0.,base+correction))>1e-10)throw std::logic_error("chain score mismatch");
            for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;c=b;int tile=b[p];std::swap(c[z],c[p]);auto& t=chain_tiles[mode-4];if(std::abs(chain_sum(c,mode)-(sum+t[tile][z]-t[tile][p]))>1e-10)throw std::logic_error("chain delta mismatch");++chain_checks;}
        }
    };
    for(auto [b,d]:q){(void)d;chain_audit(b);}
    for(int i=0;i<10000;++i){for(int p=N-1;p>0;--p){rng^=rng<<13;rng^=rng>>7;rng^=rng<<17;std::swap(random[p],random[rng%unsigned(p+1)]);}chain_audit(random);}
    std::cout<<"PASS "<<chain_checks<<" chain delta evaluations and reference graph checks\n";
    size_t policy_checks=0;
    for(unsigned mode:{6u,7u}){
        BeamStats stats;LayerBeam beam(q.back().first,h,stats,mode,true);
        bool found=false;std::string best;
        auto check=[&](int depth,const auto& nodes,size_t,unsigned){
            for(const auto& n:nodes)if(n.rank()){
                Board b=unpack(n.key);int z=blank(b),m=manhattan(b),l=line_conflict(b);
                double raw=chain_base(chain_sum(b,5),m,l,n.h(),z);
                double cost=depth<=40?64+1.90713762*raw+.80541730*m-.90332832*l+.05113979*md(z,BLANK)
                    -.20066759*downhill_degree(b,z)-.42622578*downhill_path(b,z,1u<<z,4):chain_local(b,z,raw,5);
                if(rank_v2_quantize(cost)!=n.rank())throw std::logic_error("boundary policy delta mismatch");
                ++policy_checks;
            }
        };
        beam.pass(8,1,Clock::now()+std::chrono::seconds(2),best,found,h(q.back().first),check);
        if(found&&!replay(q.back().first,best))throw std::logic_error("policy replay");
    }
    if(!policy_checks)throw std::logic_error("no policy ranks checked");
    std::cout<<"PASS "<<policy_checks<<" learned cutoff ranks vs full recomputation\n";
    size_t reverse_checks=0;
    for(const auto& [b,d]:q){if(reverse_corner::lower(b,h)>d)throw std::logic_error("reverse bound oracle");++reverse_checks;}
    size_t seeded_checks=0;
    size_t checked=0;for(size_t i=0;i<q.size();i+=17){auto [b,d]=q[i];BeamStats st;LayerBeam beam(b,h,st);std::string p;bool found=false;
        beam.pass(512,1,Clock::now()+std::chrono::seconds(2),p,found,h(b));
        if(!found||int(p.size())!=d||!replay(b,p)||st.legal!=st.inverse+st.duplicate+st.bound+st.enqueued)throw std::logic_error("beam exact audit");
        auto cp=reverse_corner::first(b,p,p.size());
        if(!cp.found)throw std::logic_error("corner witness");
        auto rp=reverse_corner::normalize(cp.board);
        auto rw=reverse_corner::to_reverse(p.substr(cp.cut),rp.rotation);
        if(!replay(rp.board,rw)||reverse_corner::from_reverse(rw,rp.rotation)!=p.substr(cp.cut))
            throw std::logic_error("reverse witness oracle");
        if(d>0){
            Options o;o.seconds=.25;o.nodes=4096;
            o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
            o.packed_index=2;o.packed_reclaim_percent=20;
            int m=0;while(neighbor(blank(b),m)<0)++m;
            o.initial_path=std::string(1,LABEL[m])+LABEL[m^1]+p;
            auto seeded=solve(b,h,o);
            if(!seeded.found||!seeded.optimal||int(seeded.path.size())!=d||seeded.lower!=d||!replay(b,seeded.path))throw std::logic_error("seeded exact oracle");
            o.initial_path="X";bool rejected=false;
            try{(void)solve(b,h,o);}catch(const std::invalid_argument&){rejected=true;}
            if(!rejected)throw std::logic_error("invalid initial witness accepted");
            ++seeded_checks;
        }
        for(unsigned mode:{1u,2u,3u,4u,5u,6u,7u,8u}){BeamStats ts;LayerBeam ranked(b,h,ts,mode);std::string p2;bool found2=false;ranked.pass(512,1,Clock::now()+std::chrono::seconds(2),p2,found2,h(b));if(!found2||int(p2.size())!=d||!replay(b,p2)||(mode>=6?ts.rank_evaluations>ts.enqueued:ts.rank_evaluations!=ts.enqueued)||(mode!=2&&ts.rank_higher_kept!=ts.diversity_reserved))throw std::logic_error("ranked beam audit");}
        ++checked;}
    std::cout<<"PASS "<<reverse_checks<<" reverse lower bound oracle states and sampled witness conversions\n";
    std::cout<<"PASS "<<seeded_checks<<" seeded exact and invalid witness checks\n";
    std::cout<<"PASS "<<checked<<" exact sampled states, BFS "<<q.size()<<'\n';
}
void run(const Case& c,const Heuristic& h,const std::string& mode,int seconds=5){
    auto start=Clock::now(),deadline=start+std::chrono::seconds(seconds);
    auto total_end=deadline;bool adaptive_seed=mode=="adaptfast"||mode=="adaptgap";
    bool policy=mode=="policy5";
    bool paired=mode=="pair5"||mode=="pairbase5";
    bool blend=mode=="blend5"||mode=="blendcore5";
    bool risk=blend||paired||policy||mode=="dual5"||mode=="risk5",short_rev=risk||mode=="short5";
    bool stall=mode=="stall8";
    unsigned look=mode=="revlook1"?1:mode=="revlook2"?2:0;
    bool reverse_mode=look||stall||short_rev||mode=="rev8"||mode=="rev25";
    int seed_budget=mode=="seed2"?2:(mode=="seed5"||adaptive_seed||reverse_mode)?5:0;
    unsigned failed_passes=0,switch_reason=0;
    unsigned policy_passes=0,policy_gain=0;
    auto last_gain=start;
    if(seed_budget)deadline=std::min(total_end,start+std::chrono::seconds(seed_budget));
    Result r;r.lower=h(c.b);BeamStats st;
    if(short_rev){
        if(seconds!=5)throw std::invalid_argument("short reverse requires 5s");
        total_end=start+std::chrono::milliseconds(4920);
        deadline=start+std::chrono::milliseconds(risk?2450:1500);
    }
    if(mode=="hybrid"){
        Options o;o.seconds=1.;o.nodes=32000000;o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
        o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;o.post_weight_until=.4;o.branch_stats=true;
        r=solve(c.b,h,o);
    }
    const int seed_length=r.found?int(r.path.size()):-1;const double seed_seconds=r.seconds;const uint64_t seed_exp=r.expanded;
    bool mix=mode=="mix3"||mode=="mix3cycle"||mode=="mix3cap8"||mode=="mix3wide"||mode=="mix3wideearly"||seed_budget;
    LayerBeam beam(c.b,h,st,mode=="ranktie"?1:mode=="rankglobal"?2:mode=="rankv2"?3:mode=="chain3"?4:mode=="chain4"?5:mode=="cutoff4"?6:mode=="diverse3"?7:mode=="diverse12"?8:mix?6:0,policy,look);
    LayerBeam diverse(c.b,h,st,7,policy||mode=="dual5"||mode=="pair5");
    unsigned diverse_passes=0,core_passes=0;
    const std::array<size_t,4> widths{512,2048,8192,32768};
    for(unsigned i=0;Clock::now()<deadline&&(!r.found||int(r.path.size())>r.lower);++i){
        size_t width=widths[std::min<size_t>(i,widths.size()-1)];
        if(paired)width=i<2?8192:32768;
        if(mode=="mix3cap8")width=std::min<size_t>(width,8192);
        if(mode=="mix3cycle"&&i>=3){static constexpr std::array<size_t,4> cycle{2048,8192,2048,32768};width=cycle[(i-3)%4];}
        if((mode=="mix3wide"||seed_budget)&&i>=4)width=65536;
        if(mode=="mix3wideearly"&&i>=3)width=65536;
        bool use_diverse=mix && i%2==1;
        if(use_diverse||mode=="diverse3"||mode=="diverse12")++diverse_passes;else ++core_passes;
        uint64_t salt=0x24c0ffeeULL+uint64_t(paired?i/2:i)*0x9e3779b97f4a7c15ULL;
        bool improved;
        // After a miss, alternate the learned and original ordering until progress.
        if(stall&&i>=3&&failed_passes%2==1){
            size_t before=r.path.size();
            LayerBeam alternative(c.b,h,st,use_diverse?7:6,true);
            improved=alternative.pass(width,salt,deadline,r.path,r.found,r.lower);
            ++policy_passes;
            policy_gain+=before-r.path.size();
        }else if(blend&&(!use_diverse||mode=="blend5")){
            improved=(use_diverse?diverse:beam).pass<true>(width,salt,deadline,r.path,r.found,r.lower);
        }else improved=(use_diverse?diverse:beam).pass(width,salt,deadline,r.path,r.found,r.lower);
        if(improved){last_gain=Clock::now();failed_passes=0;}else if(r.found)++failed_passes;
        if(risk&&r.found&&i>=(paired?1u:2u)){
            // Reassess after completed passes. A loose bound favors broader beam coverage.
            int gap=int(r.path.size())-r.lower;
            switch_reason=gap<=14?1:gap<=20?2:3;
            deadline=start+std::chrono::milliseconds(switch_reason==1?550:switch_reason==2?1500:2450);
        }
        if(adaptive_seed&&r.found){
            auto now=Clock::now();
            double elapsed=std::chrono::duration<double>(now-start).count();
            double stall=std::chrono::duration<double>(now-last_gain).count();
            int gap=int(r.path.size())-r.lower;
            // Switch at completed pass boundaries; max seed budget remains 5s.
            if(elapsed>=1.0&&mode=="adaptgap"&&gap<=4){switch_reason=1;break;}
            if(elapsed>=1.0&&failed_passes>=1&&stall>=(mode=="adaptfast"?.65:1.25)){switch_reason=2;break;}
        }
    }
    if(adaptive_seed&&!switch_reason)switch_reason=r.found&&int(r.path.size())==r.lower?3:4;
    int beam_seed=r.found?int(r.path.size()):-1;double beam_seconds=std::chrono::duration<double>(Clock::now()-start).count();
    int forward_lower=h(c.b),inverse_lower=reverse_corner::lower(c.b,h),corner_cut=-1,reverse_gain=0;
    if(c.known>=0&&inverse_lower>c.known)throw std::logic_error("PDB reverse bound");
    if(r.found&&inverse_lower>int(r.path.size()))throw std::logic_error("reverse bound above witness");
    uint64_t reverse_exp=0;double reverse_seconds=0;size_t reverse_peak=0;
    if(reverse_mode&&r.found&&int(r.path.size())>r.lower&&total_end-Clock::now()>std::chrono::milliseconds(200)){
        auto cp=reverse_corner::first(c.b,r.path);
        if(cp.found){
            corner_cut=int(cp.cut);
            auto rp=reverse_corner::normalize(cp.board);
            double cap=short_rev?1.35:mode=="rev25"?25.:8.;
            if(risk)cap=std::clamp(1.35+.18*(forward_lower-h(rp.board)-corner_cut),.35,2.1);
            Options o;o.seconds=std::min(cap,std::chrono::duration<double>(total_end-Clock::now()).count());
            o.nodes=32000000;
            o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
            o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;o.post_weight_until=std::min(2.,o.seconds*.4);o.branch_stats=true;
            o.initial_path=reverse_corner::to_reverse(r.path.substr(cp.cut),rp.rotation);
            if(!replay(rp.board,o.initial_path))throw std::logic_error("reverse seed");
            auto stamp=Clock::now();auto next=solve(rp.board,h,o);
            reverse_seconds=std::chrono::duration<double>(Clock::now()-stamp).count();
            reverse_exp=next.expanded;reverse_peak=next.peak_nodes;
            if(!next.found||next.path.size()>o.initial_path.size())throw std::logic_error("reverse lost seed");
            auto candidate=r.path.substr(0,cp.cut)+reverse_corner::from_reverse(next.path,rp.rotation);
            if(!replay(c.b,candidate)||candidate.size()>r.path.size())throw std::logic_error("reverse result");
            reverse_gain=int(r.path.size()-candidate.size());r.path=std::move(candidate);
            if(cp.cut==0)r.lower=std::max(r.lower,next.lower);
            // A conditional suffix certificate cannot certify the full path.
            if(r.lower>int(r.path.size()))throw std::logic_error("reverse certificate");
        }
    }
    uint64_t warm_exp=0;size_t warm_peak=0;
    if(seed_budget&&(!r.found||int(r.path.size())>r.lower)&&total_end-Clock::now()>std::chrono::milliseconds(100)){
        Options o;o.seconds=std::chrono::duration<double>(total_end-Clock::now()).count();o.nodes=32000000;
        o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
        o.packed_index=2;o.packed_reclaim_percent=20;o.post_weight=1.4;o.post_weight_until=std::min(2.,o.seconds*.4);o.branch_stats=true;
        if(r.found)o.initial_path=r.path;
        auto next=solve(c.b,h,o);
        if(r.found&&(!next.found||next.path.size()>r.path.size()))throw std::logic_error("lost seed");
        warm_exp=next.expanded;warm_peak=next.peak_nodes;r=std::move(next);
    }
    r.lower=std::max(r.lower,inverse_lower);
    r.seconds=std::chrono::duration<double>(Clock::now()-start).count();r.optimal=r.found&&int(r.path.size())==r.lower;r.expanded=seed_exp+st.expanded+warm_exp+reverse_exp;
    if(core_passes+diverse_passes!=st.passes)throw std::logic_error("pass accounting");
    if(st.rank_higher_kept!=st.diversity_reserved||st.diversity_layers>st.rank_truncations)throw std::logic_error("diversity accounting");
    if(st.legal!=st.inverse+st.duplicate+st.bound+st.enqueued)throw std::logic_error("branch accounting");
    if(r.found&&(!replay(c.b,r.path)||int(r.path.size())<r.lower||(c.known>=0&&int(r.path.size())<c.known)))throw std::logic_error("invalid result");
    std::cout<<c.id<<','<<r.found<<','<<r.optimal<<','<<r.lower<<','<<(r.found?int(r.path.size()):-1)<<','<<r.expanded<<','<<std::fixed<<std::setprecision(6)<<r.seconds<<','<<std::max({r.peak_nodes,st.peak_records,warm_peak,reverse_peak})<<','<<r.path<<',';
    for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(c.b[i]);
    std::cout<<','<<c.known<<','<<seed_length<<','<<seed_seconds<<','<<seed_exp<<','<<st.expanded<<','<<st.legal<<','<<st.inverse<<','<<st.duplicate<<','<<st.bound<<','<<st.enqueued<<','<<st.dropped<<','<<st.passes<<','<<st.layers<<','<<st.improvements<<','<<st.peak_records<<','<<st.rank_evaluations<<','<<st.rank_truncations<<','<<st.rank_higher_kept<<','<<st.diversity_reserved<<','<<st.diversity_layers<<','<<core_passes<<','<<diverse_passes<<','<<beam_seed<<','<<beam_seconds<<','<<warm_exp<<','<<switch_reason<<','<<forward_lower<<','<<inverse_lower<<','<<corner_cut<<','<<reverse_gain<<','<<reverse_exp<<','<<reverse_seconds<<','<<policy_passes<<','<<policy_gain<<','<<st.look_layers<<','<<st.look_candidates<<','<<st.look_evals<<','<<st.look_swaps<<','<<st.look_ns<<'\n';
}
int main(int argc,char** argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=6&&argc!=7)throw std::invalid_argument("usage: layer_beam DB CORPUS beam|hybrid offset count");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    std::string mode=argv[3];if(mode!="beam"&&mode!="hybrid"&&mode!="ranktie"&&mode!="rankglobal"&&mode!="rankv2"&&mode!="chain3"&&mode!="chain4"&&mode!="cutoff4"&&mode!="diverse3"&&mode!="diverse12"&&mode!="mix3"&&mode!="mix3cycle"&&mode!="mix3cap8"&&mode!="mix3wide"&&mode!="mix3wideearly"&&mode!="seed2"&&mode!="seed5"&&mode!="adaptfast"&&mode!="adaptgap"&&mode!="blend5"&&mode!="blendcore5"&&mode!="stall8"&&mode!="rev8"&&mode!="rev25"&&mode!="pair5"&&mode!="pairbase5"&&mode!="policy5"&&mode!="dual5"&&mode!="risk5"&&mode!="short5"&&mode!="revlook1"&&mode!="revlook2")throw std::invalid_argument("mode");
    auto cases=read(argv[2]);size_t start=std::stoul(argv[4]),n=std::stoul(argv[5]);if(start>cases.size()||n>cases.size()-start)throw std::invalid_argument("range");
    std::cout<<"case,found,optimal,lower,length,expanded,seconds,peak_nodes,path,board,known_optimal,seed_length,seed_seconds,seed_expanded,beam_expanded,beam_legal,beam_inverse,beam_duplicate,beam_bound,beam_enqueued,beam_dropped,beam_passes,beam_layers,beam_improvements,beam_peak_records,rank_evaluations,rank_truncations,rank_higher_kept,diversity_reserved,diversity_layers,core_passes,diverse_passes,beam_seed,beam_seconds,warm_exp,switch_reason,forward_lower,inverse_lower,corner_cut,reverse_gain,reverse_exp,reverse_seconds,policy_passes,policy_gain,look_layers,look_candidates,look_evals,look_swaps,look_ns\n";
    int seconds=argc==7?std::stoi(argv[6]):5;if(seconds!=5&&seconds!=10&&seconds!=30)throw std::invalid_argument("seconds");
    for(size_t i=start;i<start+n;++i)run(cases[i],h,mode,seconds);
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
