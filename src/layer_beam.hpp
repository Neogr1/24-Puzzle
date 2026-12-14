#pragma once
#include "incremental.hpp"
#include "ranked_beam_node.hpp"
#include "rank_keep.hpp"
#include "beam_rank_v2.hpp"
#include "beam_chain_rank.hpp"
#include <chrono>
#include <limits>
#include <numeric>
#include <stdexcept>
namespace p24 {
struct BeamStats {
    uint64_t expanded=0,legal=0,inverse=0,duplicate=0,bound=0,enqueued=0,dropped=0,passes=0,layers=0,improvements=0;
    size_t peak_records=0;
    uint64_t arena_reclaims=0,arena_reclaimed=0,arena_scanned=0,arena_cap_hits=0;
    double arena_seconds=0;
    uint64_t rank_evaluations=0,rank_truncations=0,rank_higher_kept=0,diversity_reserved=0,diversity_layers=0;
};
class LayerBeam {
    using Node=RankedBeamNode;
    static constexpr uint32_t NONE=UINT32_MAX;
    const Board& start;
    const Heuristic& h;
    IncrementalHeuristic inc;
    BeamStats& stats;
    unsigned rank_mode=0;
    using Clock=std::chrono::steady_clock;
    static uint64_t mix(uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
    static std::string path(const std::vector<Node>& nodes,uint32_t id){
        std::string p;for(;nodes[id].parent!=NONE;id=nodes[id].parent)p+=LABEL[nodes[id].move()];
        std::reverse(p.begin(),p.end());return p;
    }
public:
    LayerBeam(const Board& b,const Heuristic& heuristic,BeamStats& s,unsigned mode=0):start(b),h(heuristic),inc(h),stats(s),rank_mode(mode){if(mode>8||(mode&&(!h.fast_lines||h.line_fusion||h.dual_mixed||h.dynamic_partitions)))throw std::invalid_argument("beam rank mode");}
    // Incomplete search: a beam discard NEVER increases a certified lower bound.
    bool pass(size_t width,uint64_t salt,Clock::time_point deadline,std::string& best,bool& found,int lower,unsigned reclaim_interval=0){
        if(!width||width>(reclaim_interval?524288:262144))throw std::invalid_argument("beam width");
        ++stats.passes;
        int upper=found?int(best.size()):std::numeric_limits<int>::max();
        if(upper==lower)return false;
        if(start==goal()){best.clear();found=true;return true;}
        std::vector<Node> nodes,candidates;
        // Large passes have a fixed retained-record cap, so vector growth
        // cannot double an already large path arena.
        const size_t record_cap=width>65536?24000000:SIZE_MAX;
        nodes.reserve(width>65536?std::min(record_cap,width*180+1):width*32+1);candidates.reserve(width*4);
        const bool deferred=rank_mode>=6;const unsigned chain_mode=deferred?5:rank_mode;
        std::vector<double> raw_scores;if(deferred)raw_scores.reserve(width*4);
        size_t size=1;while(size<width*8)size*=2;
        std::vector<uint32_t> slots(size,NONE);
        nodes.emplace_back(pack(start),NONE,unsigned(h(start)),unsigned(blank(start)),255);
        const Key target=pack(goal());
        size_t begin=0,end=1;
        int last_reclaim=-1;
        for(int depth=0;depth<180&&begin<end&&depth<upper;++depth){
            if(Clock::now()>=deadline)return false;
            ++stats.layers;candidates.clear();raw_scores.clear();std::fill(slots.begin(),slots.end(),NONE);
            bool improved=false;
            for(size_t i=begin;i<end;++i){
                if((stats.expanded&127)==0&&Clock::now()>=deadline)return improved;
                auto r=nodes[i];if(depth+int(r.h())>=upper)continue;
                Board b=unpack(r.key);inc.reset(b);++stats.expanded;
                double tile_sum=rank_mode>=4?chain_sum(b,chain_mode):rank_mode==3?rank_v2_sum(b):0.;
                int misplaced=0;if(rank_mode&&rank_mode<3)for(int p=0;p<N;++p)misplaced+=b[p]!=BLANK&&b[p]!=p;
                for(int m=0;m<4;++m){
                    int q=neighbor(int(r.z()),m);if(q<0)continue;++stats.legal;
                    if(r.move()!=255&&unsigned(m)==(r.move()^1)){++stats.inverse;continue;}
                    int tile=b[q];Key k=moved_key(r.key,int(r.z()),q,tile);
                    size_t slot=Hash{}(k)&(size-1);
                    while(slots[slot]!=NONE&&candidates[slots[slot]].key!=k)slot=(slot+1)&(size-1);
                    if(slots[slot]!=NONE){++stats.duplicate;continue;}
                    int lc=0;int z=int(r.z());std::swap(b[z],b[q]);int v=inc.after(b,tile,q,z,rank_mode?&lc:nullptr);std::swap(b[z],b[q]);
                    if(depth+1+v>=upper){++stats.bound;continue;}
                    ++stats.enqueued;
                    if(k==target){
                        auto p=path(nodes,uint32_t(i));p+=LABEL[m];
                        if(!replay(start,p)||int(p.size())!=depth+1||int(p.size())<lower)throw std::logic_error("invalid beam solution");
                        best=std::move(p);found=true;upper=int(best.size());++stats.improvements;improved=true;
                    }
                    unsigned rank=0;if(deferred){const auto& table=chain_tiles[1];raw_scores.push_back(chain_base(tile_sum+table[tile][z]-table[tile][q],inc.child_md(tile,q,z),lc,v,q));}else if(rank_mode){if(rank_mode>=4){std::swap(b[z],b[q]);const auto& table=chain_tiles[rank_mode-4];rank=rank_v2_quantize(chain_score(b,q,tile_sum+table[tile][z]-table[tile][q],inc.child_md(tile,q,z),lc,v,rank_mode));std::swap(b[z],b[q]);}else rank=rank_mode==3?rank_v2_quantize(rank_v2_score(tile_sum+rank_v2_tiles[tile][z]-rank_v2_tiles[tile][q],inc.child_md(tile,q,z),lc,v,q)):beam_rank(inc.child_md(tile,q,z),lc,v,misplaced+int(tile==q)-int(tile==z),q);++stats.rank_evaluations;}
                    slots[slot]=uint32_t(candidates.size());candidates.emplace_back(k,uint32_t(i),unsigned(v),unsigned(q),unsigned(m),rank);
                }
                stats.peak_records=std::max(stats.peak_records,nodes.size()+candidates.size());
                if(improved)return true; // finish accounting for the expanded parent
            }
            stats.peak_records=std::max(stats.peak_records,nodes.size()+candidates.size());
            if(candidates.empty())break;
            auto better=[&](const Node& a,const Node& b){
                if(rank_mode==2){unsigned ar=256*a.h()+a.rank(),br=256*b.h()+b.rank();if(ar!=br)return ar<br;}
                if(a.h()!=b.h())return a.h()<b.h();
                if((rank_mode==1||rank_mode>=3)&&a.rank()!=b.rank())return a.rank()<b.rank();
                auto x=mix(a.key.lo^mix(a.key.hi^salt)),y=mix(b.key.lo^mix(b.key.hi^salt));
                if(x!=y)return x<y;
                return a.key.lo!=b.key.lo?a.key.lo<b.key.lo:a.key.hi<b.key.hi;
            };
            if(candidates.size()>width){
                unsigned cutoff=0;size_t quota=0;
                if(rank_mode){
                    std::array<size_t,512> counts{};for(const auto& n:candidates)++counts[n.h()];
                    size_t sum=0;while(cutoff<511&&(sum+=counts[cutoff])<width)++cutoff;++stats.rank_truncations;
                    const size_t boundary_keep=width-(sum-counts[cutoff]);
                    // Only exchange original boundary slots. Never sacrifice a strictly better h.
                    if(rank_mode>=7&&cutoff<=509){
                        quota=std::min({width/(rank_mode==7?32u:8u),boundary_keep,counts[cutoff+2]});
                    }
                    if(deferred){
                        if(raw_scores.size()!=candidates.size())throw std::logic_error("deferred scores");
                        const bool partial_boundary=boundary_keep>quota&&boundary_keep-quota<counts[cutoff];
                        const bool partial_explore=quota&&quota<counts[cutoff+2];
                        for(size_t j=0;j<candidates.size();++j){
                            auto& n=candidates[j];
                            if(!((partial_boundary&&n.h()==cutoff)||(partial_explore&&n.h()==cutoff+2)))continue;
                            const unsigned rank=rank_v2_quantize(chain_local(unpack(n.key),int(n.z()),raw_scores[j],5));
                            n.meta=(n.meta&((1u<<17)-1))|(rank<<17);++stats.rank_evaluations;
                        }
                    }
                }
                const size_t core=width-quota;
                if(core)std::nth_element(candidates.begin(),candidates.begin()+core,candidates.end(),better);
                if(quota){
                    auto first=candidates.begin()+core;
                    auto last=std::partition(first,candidates.end(),[&](const Node& n){return n.h()==cutoff+2;});
                    if(size_t(last-first)<quota)throw std::logic_error("diversity quota");
                    if(size_t(last-first)>quota)std::nth_element(first,first+quota,last,better);
                    stats.diversity_reserved+=quota;++stats.diversity_layers;
                }
                if(rank_mode)for(size_t j=0;j<width;++j)stats.rank_higher_kept+=candidates[j].h()>cutoff;
                stats.dropped+=candidates.size()-width;candidates.resize(width);
            }
            // Retain exactly the ancestor closure of the next live layer.
            // No rank, candidate order, depth, or board is changed.
            if(reclaim_interval&&((depth-last_reclaim>=int(reclaim_interval)&&nodes.size()>=width*reclaim_interval)||candidates.size()>record_cap-nodes.size())){
                auto stamp=Clock::now();
                RankKeep keep(nodes.size());
                for(const auto& n:candidates){
                    if(n.parent>=nodes.size())throw std::logic_error("candidate ancestor");
                    keep.mark(n.parent);
                }
                for(size_t i=nodes.size();i-->0;)if(keep.has(i)&&nodes[i].parent!=NONE){
                    if(nodes[i].parent>=i)throw std::logic_error("ancestor order");
                    keep.mark(nodes[i].parent);
                }
                const size_t old=nodes.size(),retained=keep.seal();
                // Mark/compact atomically: every surviving path remains valid.
                uint32_t dest=0;
                for(size_t i=0;i<old;++i)if(keep.has(i)){
                    auto n=nodes[i];
                    if(n.parent!=NONE){
                        n.parent=keep.rank(n.parent);
                        if(n.parent>=dest)throw std::logic_error("reclaim ancestor order");
                    }
                    nodes[dest++]=n;
                }
                if(dest!=retained)throw std::logic_error("reclaim count");
                for(auto& n:candidates)n.parent=keep.rank(n.parent);
                nodes.resize(retained);
                ++stats.arena_reclaims;stats.arena_reclaimed+=old-retained;stats.arena_scanned+=old;
                stats.arena_seconds+=std::chrono::duration<double>(Clock::now()-stamp).count();
                last_reclaim=depth;
            }
            if(candidates.size()>record_cap-nodes.size()){++stats.arena_cap_hits;return false;}
            begin=nodes.size();nodes.insert(nodes.end(),candidates.begin(),candidates.end());end=nodes.size();
        }
        return false;
    }
};
}
