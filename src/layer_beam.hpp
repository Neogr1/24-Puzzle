#pragma once
#include "incremental.hpp"
#include "ranked_beam_node.hpp"
#include "beam_rank_v2.hpp"
#include "beam_chain_rank.hpp"
#include <chrono>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
namespace p24 {
struct BeamStats {
    uint64_t expanded=0,legal=0,inverse=0,duplicate=0,bound=0,enqueued=0,dropped=0,passes=0,layers=0,improvements=0;
    size_t peak_records=0;
    uint64_t vector_evaluations=0,vector_swaps=0,archive_saved=0,archive_resumes=0,archive_improvements=0,archive_seed_count=0;
    uint64_t rank_evaluations=0,rank_truncations=0,rank_higher_kept=0,diversity_reserved=0,diversity_layers=0;
};
// Bounded reusable frontier of dropped prefixes. A saved path is a witness
// to the exact board; its score is not a proof of a search lower bound.
struct BeamArchive {
    struct Seed{Key key;std::string path;unsigned h;};
    std::vector<Seed> seeds;
    std::unordered_set<Key,Hash> known;
    static bool better(const Seed& a,const Seed& b){
        auto f=a.path.size()+a.h,g=b.path.size()+b.h;
        if(f!=g)return f<g;
        if(a.path.size()!=b.path.size())return a.path.size()>b.path.size();
        if(a.key.lo!=b.key.lo)return a.key.lo<b.key.lo;
        return a.key.hi<b.key.hi;
    }
    bool save(Seed x){
        if(known.contains(x.key)||known.size()>=32768)return false;
        if(seeds.size()>=256){
            auto worst=std::max_element(seeds.begin(),seeds.end(),better);
            if(!better(x,*worst))return false;
            *worst=std::move(x);known.insert(worst->key);
        }else{known.insert(x.key);seeds.push_back(std::move(x));}
        return true;
    }
    std::vector<Seed> take_cohort(int upper,size_t limit){
        std::erase_if(seeds,[&](const Seed& x){return x.path.size()+x.h>=size_t(upper);});
        if(seeds.empty())return {};
        std::array<size_t,181> counts{};
        size_t minf=SIZE_MAX;
        for(const auto& x:seeds)minf=std::min(minf,x.path.size()+x.h);
        for(const auto& x:seeds)if(x.path.size()+x.h<=minf+2&&x.path.size()<counts.size())++counts[x.path.size()];
        size_t depth=0;
        for(size_t d=1;d<counts.size();++d)if(counts[d]>=counts[depth]&&counts[d])depth=d;
        std::vector<Seed> group;
        for(size_t i=0;i<seeds.size();){
            if(seeds[i].path.size()==depth&&seeds[i].path.size()+seeds[i].h<=minf+2){
                group.push_back(std::move(seeds[i]));seeds[i]=std::move(seeds.back());seeds.pop_back();
            }else ++i;
        }
        std::sort(group.begin(),group.end(),better);
        while(group.size()>limit){seeds.push_back(std::move(group.back()));group.pop_back();}
        return group;
    }
    bool take(int upper,Seed& out){
        std::erase_if(seeds,[&](const Seed& x){return x.path.size()+x.h>=size_t(upper);});
        if(seeds.empty())return false;
        auto it=std::min_element(seeds.begin(),seeds.end(),better);
        out=std::move(*it);*it=std::move(seeds.back());seeds.pop_back();return true;
    }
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
    bool pass(size_t width,uint64_t salt,Clock::time_point deadline,std::string& best,bool& found,int lower,bool vector_diversity=false,BeamArchive* archive=nullptr,bool resume=false,bool cohort=false){
        if(!width||width>65536)throw std::invalid_argument("beam width");
        ++stats.passes;
        int upper=found?int(best.size()):std::numeric_limits<int>::max();
        if(upper==lower)return false;
        if(start==goal()){best.clear();found=true;return true;}
        std::vector<Node> nodes,candidates;
        nodes.reserve(width*32+1);candidates.reserve(width*4);
        const bool deferred=rank_mode>=6;const unsigned chain_mode=deferred?5:rank_mode;
        std::vector<double> raw_scores;if(deferred)raw_scores.reserve(width*4);
        size_t size=1;while(size<width*8)size*=2;
        std::vector<uint32_t> slots(size,NONE);
        std::vector<std::string> prefixes;
        std::vector<BeamArchive::Seed> group;
        if(archive&&resume){
            if(cohort)group=archive->take_cohort(upper,std::min<size_t>(width,64));
            else{BeamArchive::Seed seed;if(archive->take(upper,seed))group.push_back(std::move(seed));}
        }
        int initial_depth=0;
        if(group.empty()){
            nodes.emplace_back(pack(start),NONE,unsigned(h(start)),unsigned(blank(start)),255);
            prefixes.emplace_back();
        }else{
            initial_depth=int(group.front().path.size());
            for(auto& seed:group){
                Board root=start;int z=blank(root);unsigned previous=255;
                if(int(seed.path.size())!=initial_depth)throw std::logic_error("cohort depth");
                for(char m:seed.path){
                    previous=unsigned(std::find(LABEL,LABEL+4,m)-LABEL);
                    int q=previous<4?neighbor(z,int(previous)):-1;
                    if(q<0)throw std::logic_error("archive prefix illegal");
                    std::swap(root[z],root[q]);z=q;
                }
                if(pack(root)!=seed.key||h(root)!=int(seed.h))throw std::logic_error("archive witness");
                nodes.emplace_back(seed.key,NONE,seed.h,unsigned(z),previous);
                prefixes.push_back(std::move(seed.path));
            }
            ++stats.archive_resumes;stats.archive_seed_count+=prefixes.size();
        }
        auto full_path=[&](uint32_t id){
            uint32_t root=id;
            while(nodes[root].parent!=NONE)root=nodes[root].parent;
            return prefixes.at(root)+path(nodes,id);
        };
        const Key target=pack(goal());
        size_t begin=0,end=nodes.size();
        for(int depth=initial_depth;depth<180&&begin<end&&depth<upper;++depth){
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
                        auto p=full_path(uint32_t(i));p+=LABEL[m];
                        if(!replay(start,p)||int(p.size())!=depth+1||int(p.size())<lower)throw std::logic_error("invalid beam solution");
                        best=std::move(p);found=true;upper=int(best.size());++stats.improvements;if(initial_depth)++stats.archive_improvements;improved=true;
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
                if(vector_diversity&&rank_mode>=6){
                    // Only exchange equal-h boundary states. Limit exact vector
                    // evaluation to 128 kept and 512 discarded samples per layer.
                    auto vec=[&](const Node& n){
                        inc.reset(unpack(n.key));auto v=inc.vector4();
                        uint32_t key=0;
                        for(unsigned k=0;k<4;++k){if(v[k]<0||v[k]>255)throw std::logic_error("PDB vector range");key|=uint32_t(v[k]/2)<<(8*k);}
                        ++stats.vector_evaluations;return key;
                    };
                    std::vector<std::pair<size_t,uint32_t>> kept;
                    std::unordered_map<uint32_t,unsigned> freq;
                    size_t step=std::max<size_t>(1,width/128);
                    for(size_t j=0;j<width&&kept.size()<128;j+=step)if(candidates[j].h()==cutoff){
                        auto k=vec(candidates[j]);kept.emplace_back(j,k);++freq[k];
                    }
                    size_t tail=candidates.size()-width;
                    size_t jump=std::max<size_t>(1,tail/512),checked=0,swaps=0;
                    for(size_t j=width;j<candidates.size()&&checked<512&&swaps<32;j+=jump){
                        if(candidates[j].h()!=cutoff)continue;
                        ++checked;auto k=vec(candidates[j]);if(freq.contains(k))continue;
                        auto it=std::max_element(kept.begin(),kept.end(),[&](auto a,auto b){return freq.at(a.second)<freq.at(b.second);});
                        if(it==kept.end()||freq.at(it->second)<2)continue;
                        --freq.at(it->second);++freq[k];it->second=k;
                        std::swap(candidates[it->first],candidates[j]);++swaps;++stats.vector_swaps;
                    }
                }
                if(archive&&depth>=15){
                    // Sample up to 32 discarded states, keep up to four
                    // promising witnesses at this depth across all passes.
                    std::vector<size_t> ids;
                    size_t tail=candidates.size()-width,step=std::max<size_t>(1,tail/32);
                    for(size_t j=width;j<candidates.size()&&ids.size()<32;j+=step)
                        if(depth+1+int(candidates[j].h())<upper&&candidates[j].h()<=cutoff+2)ids.push_back(j);
                    std::sort(ids.begin(),ids.end(),[&](size_t a,size_t b){return better(candidates[a],candidates[b]);});
                    for(size_t k=0;k<std::min<size_t>(4,ids.size());++k){
                        const auto& n=candidates[ids[k]];
                        auto p=full_path(n.parent)+LABEL[n.move()];
                        if(p.size()!=size_t(depth+1))throw std::logic_error("archive depth");
                        if(archive->save({n.key,std::move(p),n.h()}))++stats.archive_saved;
                    }
                }
                if(rank_mode)for(size_t j=0;j<width;++j)stats.rank_higher_kept+=candidates[j].h()>cutoff;
                stats.dropped+=candidates.size()-width;candidates.resize(width);
            }
            begin=nodes.size();nodes.insert(nodes.end(),candidates.begin(),candidates.end());end=nodes.size();
        }
        return false;
    }
};
}
