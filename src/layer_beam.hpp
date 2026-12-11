#pragma once
#include "incremental.hpp"
#include "beam_expanded_tt.hpp"
#include <optional>
#include <chrono>
#include <limits>
#include <numeric>
#include <stdexcept>
namespace p24 {
struct BeamStats {
    uint64_t expanded=0,legal=0,inverse=0,duplicate=0,bound=0,enqueued=0,dropped=0,passes=0,layers=0,improvements=0;
    size_t peak_records=0;
    uint64_t tt_hits=0,tt_stores=0,tt_replacements=0;
    size_t tt_bytes=0;
};
class LayerBeam {
    struct Node{Key key;uint32_t parent;uint16_t h;uint8_t z,move;};
    static constexpr uint32_t NONE=UINT32_MAX;
    const Board& start;
    const Heuristic& h;
    IncrementalHeuristic inc;
    BeamStats& stats;
    std::optional<BeamExpandedTT<Key,Hash>> tt;
    using Clock=std::chrono::steady_clock;
    static uint64_t mix(uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
    static std::string path(const std::vector<Node>& nodes,uint32_t id){
        std::string p;for(;nodes[id].parent!=NONE;id=nodes[id].parent)p+=LABEL[nodes[id].move];
        std::reverse(p.begin(),p.end());return p;
    }
public:
    LayerBeam(const Board& b,const Heuristic& heuristic,BeamStats& s,unsigned tt_bits=0):start(b),h(heuristic),inc(h),stats(s){if(tt_bits){tt.emplace(tt_bits);stats.tt_bytes=tt->bytes();}}
    // Incomplete search: a beam discard NEVER increases a certified lower bound.
    bool pass(size_t width,uint64_t salt,Clock::time_point deadline,std::string& best,bool& found,int lower){
        if(!width||width>65536)throw std::invalid_argument("beam width");
        ++stats.passes;
        if(tt)tt->begin_pass();
        int upper=found?int(best.size()):std::numeric_limits<int>::max();
        if(upper==lower)return false;
        if(start==goal()){best.clear();found=true;return true;}
        std::vector<Node> nodes,candidates;
        nodes.reserve(width*32+1);candidates.reserve(width*4);
        size_t size=1;while(size<width*8)size*=2;
        std::vector<uint32_t> slots(size,NONE);
        nodes.push_back({pack(start),NONE,uint16_t(h(start)),uint8_t(blank(start)),255});
        const Key target=pack(goal());
        size_t begin=0,end=1;
        for(int depth=0;depth<180&&begin<end&&depth<upper;++depth){
            if(Clock::now()>=deadline)return false;
            ++stats.layers;candidates.clear();std::fill(slots.begin(),slots.end(),NONE);
            bool improved=false;
            for(size_t i=begin;i<end;++i){
                if((stats.expanded&127)==0&&Clock::now()>=deadline)return improved;
                auto r=nodes[i];if(depth+int(r.h)>=upper)continue;
                Board b=unpack(r.key);inc.reset(b);++stats.expanded;
                if(tt){++stats.tt_stores;stats.tt_replacements+=tt->remember(r.key,unsigned(depth));}
                for(int m=0;m<4;++m){
                    int q=neighbor(r.z,m);if(q<0)continue;++stats.legal;
                    if(r.move!=255&&m==(r.move^1)){++stats.inverse;continue;}
                    int tile=b[q];Key k=moved_key(r.key,r.z,q,tile);
                    if(tt&&tt->contains(k,unsigned(depth+1))){++stats.duplicate;++stats.tt_hits;continue;}
                    size_t slot=Hash{}(k)&(size-1);
                    while(slots[slot]!=NONE&&candidates[slots[slot]].key!=k)slot=(slot+1)&(size-1);
                    if(slots[slot]!=NONE){++stats.duplicate;continue;}
                    std::swap(b[r.z],b[q]);int v=inc.after(b,tile,q,r.z);std::swap(b[r.z],b[q]);
                    if(depth+1+v>=upper){++stats.bound;continue;}
                    ++stats.enqueued;
                    if(k==target){
                        auto p=path(nodes,uint32_t(i));p+=LABEL[m];
                        if(!replay(start,p)||int(p.size())!=depth+1||int(p.size())<lower)throw std::logic_error("invalid beam solution");
                        best=std::move(p);found=true;upper=int(best.size());++stats.improvements;improved=true;
                    }
                    slots[slot]=uint32_t(candidates.size());candidates.push_back({k,uint32_t(i),uint16_t(v),uint8_t(q),uint8_t(m)});
                }
                stats.peak_records=std::max(stats.peak_records,nodes.size()+candidates.size());
                if(improved)return true; // finish accounting for the expanded parent
            }
            stats.peak_records=std::max(stats.peak_records,nodes.size()+candidates.size());
            if(candidates.empty())break;
            auto better=[&](const Node& a,const Node& b){
                if(a.h!=b.h)return a.h<b.h;
                auto x=mix(a.key.lo^mix(a.key.hi^salt)),y=mix(b.key.lo^mix(b.key.hi^salt));
                if(x!=y)return x<y;
                return a.key.lo!=b.key.lo?a.key.lo<b.key.lo:a.key.hi<b.key.hi;
            };
            if(candidates.size()>width){
                std::nth_element(candidates.begin(),candidates.begin()+width,candidates.end(),better);
                stats.dropped+=candidates.size()-width;candidates.resize(width);
            }
            begin=nodes.size();nodes.insert(nodes.end(),candidates.begin(),candidates.end());end=nodes.size();
        }
        return false;
    }
};
}
