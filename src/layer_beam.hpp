#pragma once
#include "incremental.hpp"
#include "ranked_beam_node.hpp"
#include "inversion_pair.hpp"
#include <chrono>
#include <limits>
#include <numeric>
#include <stdexcept>
namespace p24 {
struct BeamStats {
    uint64_t expanded=0,legal=0,inverse=0,duplicate=0,bound=0,enqueued=0,dropped=0,passes=0,layers=0,improvements=0;
    size_t peak_records=0;
    uint64_t rank_evaluations=0,rank_truncations=0,rank_higher_kept=0;
    uint64_t id_gate_passes=0,id_gate_checks=0,id_gate_pruned=0;
};
class LayerBeam {
    using Node=RankedBeamNode;
    static constexpr uint32_t NONE=UINT32_MAX;
    const Board& start;
    const Heuristic& h;
    IncrementalHeuristic inc;
    BeamStats& stats;
    unsigned rank_mode=0,gate_mode=0;
    using Clock=std::chrono::steady_clock;
    static uint64_t mix(uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
    static std::string path(const std::vector<Node>& nodes,uint32_t id){
        std::string p;for(;nodes[id].parent!=NONE;id=nodes[id].parent)p+=LABEL[nodes[id].move()];
        std::reverse(p.begin(),p.end());return p;
    }
public:
    LayerBeam(const Board& b,const Heuristic& heuristic,BeamStats& s,unsigned mode=0,unsigned gate=0):start(b),h(heuristic),inc(h),stats(s),rank_mode(mode),gate_mode(gate){if(gate>2||(gate&&mode!=1)||mode>2||(mode&&(!h.fast_lines||h.line_fusion||h.dual_mixed||h.dynamic_partitions)))throw std::invalid_argument("beam rank mode");}
    // Incomplete search: a beam discard NEVER increases a certified lower bound.
    bool pass(size_t width,uint64_t salt,Clock::time_point deadline,std::string& best,bool& found,int lower){
        if(!width||width>65536)throw std::invalid_argument("beam width");
        ++stats.passes;
        int upper=found?int(best.size()):std::numeric_limits<int>::max();
        if(upper==lower)return false;
        // Alternate speculative gated passes with unrestricted passes. Never raise a proof bound.
        const bool gate=found&&gate_mode&&stats.passes%2==0;
        const int target_len=gate?upper-2:0;
        const int root_id=gate?InversionPair::from(start).value():0;
        const int x100=gate_mode==2?std::clamp((target_len-2)*100/std::max(1,root_id),100,202):145;
        if(gate)++stats.id_gate_passes;
        if(start==goal()){best.clear();found=true;return true;}
        std::vector<Node> nodes,candidates;
        nodes.reserve(width*32+1);candidates.reserve(width*4);
        size_t size=1;while(size<width*8)size*=2;
        std::vector<uint32_t> slots(size,NONE);
        nodes.emplace_back(pack(start),NONE,unsigned(h(start)),unsigned(blank(start)),255);
        const Key target=pack(goal());
        size_t begin=0,end=1;
        for(int depth=0;depth<180&&begin<end&&depth<upper;++depth){
            if(Clock::now()>=deadline)return false;
            ++stats.layers;candidates.clear();std::fill(slots.begin(),slots.end(),NONE);
            bool improved=false;
            for(size_t i=begin;i<end;++i){
                if((stats.expanded&127)==0&&Clock::now()>=deadline)return improved;
                auto r=nodes[i];if(depth+int(r.h())>=upper)continue;
                Board b=unpack(r.key);inc.reset(b);++stats.expanded;
                const bool gate_layer=gate&&target_len-depth-1>30;
                const InversionPair parent_id=gate_layer?InversionPair::from(b):InversionPair{};
                int misplaced=0;if(rank_mode)for(int p=0;p<N;++p)misplaced+=b[p]!=BLANK&&b[p]!=p;
                for(int m=0;m<4;++m){
                    int q=neighbor(int(r.z()),m);if(q<0)continue;++stats.legal;
                    if(r.move()!=255&&unsigned(m)==(r.move()^1)){++stats.inverse;continue;}
                    int tile=b[q];Key k=moved_key(r.key,int(r.z()),q,tile);
                    size_t slot=Hash{}(k)&(size-1);
                    while(slots[slot]!=NONE&&candidates[slots[slot]].key!=k)slot=(slot+1)&(size-1);
                    if(slots[slot]!=NONE){++stats.duplicate;continue;}
                    if(gate_layer){++stats.id_gate_checks;const int id=parent_id.after(b,q,int(r.z())).value();if(x100*id>100*(target_len-depth-1)){++stats.id_gate_pruned;continue;}}
                    int lc=0;int z=int(r.z());std::swap(b[z],b[q]);int v=inc.after(b,tile,q,z,rank_mode?&lc:nullptr);std::swap(b[z],b[q]);
                    if(depth+1+v>=upper){++stats.bound;continue;}
                    ++stats.enqueued;
                    if(k==target){
                        auto p=path(nodes,uint32_t(i));p+=LABEL[m];
                        if(!replay(start,p)||int(p.size())!=depth+1||int(p.size())<lower)throw std::logic_error("invalid beam solution");
                        best=std::move(p);found=true;upper=int(best.size());++stats.improvements;improved=true;
                    }
                    unsigned rank=0;if(rank_mode){rank=beam_rank(inc.child_md(tile,q,z),lc,v,misplaced+int(tile==q)-int(tile==z),q);++stats.rank_evaluations;}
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
                if(rank_mode==1&&a.rank()!=b.rank())return a.rank()<b.rank();
                auto x=mix(a.key.lo^mix(a.key.hi^salt)),y=mix(b.key.lo^mix(b.key.hi^salt));
                if(x!=y)return x<y;
                return a.key.lo!=b.key.lo?a.key.lo<b.key.lo:a.key.hi<b.key.hi;
            };
            if(candidates.size()>width){
                unsigned cutoff=0;if(rank_mode){std::array<size_t,512> counts{};for(const auto& n:candidates)++counts[n.h()];size_t sum=0;while(cutoff<511&&(sum+=counts[cutoff])<width)++cutoff;++stats.rank_truncations;}
                std::nth_element(candidates.begin(),candidates.begin()+width,candidates.end(),better);
                if(rank_mode)for(size_t j=0;j<width;++j)stats.rank_higher_kept+=candidates[j].h()>cutoff;
                stats.dropped+=candidates.size()-width;candidates.resize(width);
            }
            begin=nodes.size();nodes.insert(nodes.end(),candidates.begin(),candidates.end());end=nodes.size();
        }
        return false;
    }
};
}
