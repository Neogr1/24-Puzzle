#pragma once
#include "incremental.hpp"
#include "ranked_beam_node.hpp"
#include "beam_rank_v2.hpp"
#include "beam_chain_rank.hpp"
#include <chrono>
#include <type_traits>
#include <limits>
#include <numeric>
#include <stdexcept>
namespace p24 {
// Rank-only conditional lookahead. The incoming inverse edge is excluded
// because this beam will not expand it. Never write this value into state h.
inline std::pair<int,int> boundary_look(Board b,int previous,unsigned depth,IncrementalHeuristic& inc,uint64_t& calls){
    if(b==goal())return {0,1};
    int z=blank(b),best=512,ways=0;inc.reset(b);
    for(int m=0;m<4;++m){
        int q=neighbor(z,m);if(q<0||q==previous)continue;
        int t=b[q];std::swap(b[z],b[q]);int v=inc.after(b,t,q,z);++calls;
        int score=1+v;
        if(depth==2&&v!=0){
            inc.move(b,t,q,z);
            int second=512;
            for(int a=0;a<4;++a){
                int p=neighbor(q,a);if(p<0||p==z)continue;
                int u=b[p];std::swap(b[q],b[p]);second=std::min(second,inc.after(b,u,p,q));++calls;
                std::swap(b[q],b[p]);
            }
            std::swap(b[z],b[q]);inc.move(b,t,z,q);
            score=std::max(score,2+second);
        }else std::swap(b[z],b[q]);
        if(score<best){best=score;ways=1;}else if(score==best)++ways;
    }
    return {best,ways};
}
struct BeamStats {
    uint64_t expanded=0,legal=0,inverse=0,duplicate=0,bound=0,enqueued=0,dropped=0,passes=0,layers=0,improvements=0;
    size_t peak_records=0;
    uint64_t look_layers=0,look_candidates=0,look_evals=0,look_swaps=0,look_ns=0;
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
    bool boundary_policy;
    unsigned look_depth=0;
    using Clock=std::chrono::steady_clock;
    static uint64_t mix(uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
    static std::string path(const std::vector<Node>& nodes,uint32_t id){
        std::string p;for(;nodes[id].parent!=NONE;id=nodes[id].parent)p+=LABEL[nodes[id].move()];
        std::reverse(p.begin(),p.end());return p;
    }
public:
    LayerBeam(const Board& b,const Heuristic& heuristic,BeamStats& s,unsigned mode=0,bool policy=false,unsigned look=0):start(b),h(heuristic),inc(h),stats(s),rank_mode(mode),boundary_policy(policy),look_depth(look){if(look>2||(look&&mode!=6))throw std::invalid_argument("look rank mode");if(mode>8||(mode&&(!h.fast_lines||h.line_fusion||h.dual_mixed||h.dynamic_partitions)))throw std::invalid_argument("beam rank mode");}
    // Incomplete search: a beam discard NEVER increases a certified lower bound.
    template<bool Blend=false,class Observer=std::nullptr_t>
    bool pass(size_t width,uint64_t salt,Clock::time_point deadline,std::string& best,bool& found,int lower,Observer observe=nullptr){
        if(!width||width>65536)throw std::invalid_argument("beam width");
        ++stats.passes;
        int upper=found?int(best.size()):std::numeric_limits<int>::max();
        if(upper==lower)return false;
        if(start==goal()){best.clear();found=true;return true;}
        std::vector<Node> nodes,candidates;
        nodes.reserve(width*32+1);candidates.reserve(width*4);
        const bool deferred=rank_mode>=6;const unsigned chain_mode=deferred?5:rank_mode;
        std::vector<double> raw_scores;if(deferred)raw_scores.reserve(width*4);
        std::vector<std::array<uint8_t,2>> distances;
        if constexpr(Blend)distances.reserve(width*4);
        size_t size=1;while(size<width*8)size*=2;
        std::vector<uint32_t> slots(size,NONE);
        nodes.emplace_back(pack(start),NONE,unsigned(h(start)),unsigned(blank(start)),255);
        const Key target=pack(goal());
        size_t begin=0,end=1;
        for(int depth=0;depth<180&&begin<end&&depth<upper;++depth){
            if(Clock::now()>=deadline)return false;
            ++stats.layers;candidates.clear();raw_scores.clear();std::fill(slots.begin(),slots.end(),NONE);
            bool improved=false;
            const bool learned=boundary_policy&&depth<40;
            if constexpr(Blend)distances.clear();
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
                    unsigned rank=0;if(deferred){const auto& table=chain_tiles[1];int m=inc.child_md(tile,q,z);
                        double raw=chain_base(tile_sum+table[tile][z]-table[tile][q],m,lc,v,q);
                        // Pairwise preference only. The shift keeps the packed score positive.
                        if(learned)raw=64+1.90713762*raw+.80541730*m-.90332832*lc+.05113979*md(q,BLANK);
                        if constexpr(Blend)if(depth<40)distances.push_back({uint8_t(m),uint8_t(lc)});
                        raw_scores.push_back(raw);}else if(rank_mode){if(rank_mode>=4){std::swap(b[z],b[q]);const auto& table=chain_tiles[rank_mode-4];rank=rank_v2_quantize(chain_score(b,q,tile_sum+table[tile][z]-table[tile][q],inc.child_md(tile,q,z),lc,v,rank_mode));std::swap(b[z],b[q]);}else rank=rank_mode==3?rank_v2_quantize(rank_v2_score(tile_sum+rank_v2_tiles[tile][z]-rank_v2_tiles[tile][q],inc.child_md(tile,q,z),lc,v,q)):beam_rank(inc.child_md(tile,q,z),lc,v,misplaced+int(tile==q)-int(tile==z),q);++stats.rank_evaluations;}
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
                            Board child=unpack(n.key);int blank_pos=int(n.z());
                            double score;
                            if constexpr(Blend){
                                if(depth<40){
                                    auto [m,l]=distances[j];
                                    int degree=downhill_degree(child,blank_pos);
                                    int path4=downhill_path(child,blank_pos,1u<<blank_pos,4);
                                    double raw=raw_scores[j];
                                    double core=std::max(0.,raw+(.49426770838632905-.0730330678907805*degree
                                        +.0004227221284849833*direct_chain(child,blank_pos)-.10601872597489809*path4));
                                    double adjusted=raw+(.80541730*m-.90332832*l+.05113979*md(blank_pos,BLANK)
                                        -.20066759*degree-.42622578*path4)/1.90713762;
                                    score=16+.75*core+.25*adjusted;
                                }else score=chain_local(child,blank_pos,raw_scores[j],5);
                            }else score=learned?raw_scores[j]-.20066759*downhill_degree(child,blank_pos)
                                -.42622578*downhill_path(child,blank_pos,1u<<blank_pos,4)
                                :chain_local(child,blank_pos,raw_scores[j],5);
                            const unsigned rank=rank_v2_quantize(std::clamp(score,0.,127.98));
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
                // Reconsider only a narrow, same-h band at the core cutoff.
                // No teacher label, no h modification, no change to beam width.
                if(look_depth&&depth<40&&quota==0&&Clock::now()<deadline){
                    auto stamp=Clock::now();
                    std::vector<size_t> kept,dropped;
                    for(size_t j=0;j<candidates.size();++j)if(candidates[j].h()==cutoff)
                        (j<width?kept:dropped).push_back(j);
                    size_t band=std::min({size_t(128),std::max(size_t(1),width/32),kept.size(),dropped.size()});
                    if(band){
                        auto prefer=[&](size_t a,size_t b){return better(candidates[a],candidates[b]);};
                        auto worse=[&](size_t a,size_t b){return prefer(b,a);};
                        if(kept.size()>band)std::nth_element(kept.begin(),kept.begin()+band,kept.end(),worse);
                        if(dropped.size()>band)std::nth_element(dropped.begin(),dropped.begin()+band,dropped.end(),prefer);
                        kept.resize(band);dropped.resize(band);
                        struct Ranked {size_t i;int score,ways;};
                        std::vector<Ranked> pool;pool.reserve(2*band);
                        bool complete=true;
                        for(auto* group:{&kept,&dropped}){
                            for(size_t j:*group){
                                if(Clock::now()>=deadline){complete=false;break;}
                                auto& n=candidates[j];
                                int prev=neighbor(n.z(),n.move()^1);
                                auto [v,count]=boundary_look(unpack(n.key),prev,look_depth,inc,stats.look_evals);
                                pool.push_back({j,v,count});++stats.look_candidates;
                            }
                            if(!complete)break;
                        }
                        if(complete){
                            ++stats.look_layers;
                            std::sort(pool.begin(),pool.end(),[&](auto a,auto b){
                                if(a.score!=b.score)return a.score<b.score;
                                if(a.ways!=b.ways)return a.ways>b.ways;
                                return prefer(a.i,b.i);
                            });
                            std::vector<size_t> enter,leave;
                            for(size_t j=0;j<pool.size();++j){
                                if(j<band&&pool[j].i>=width)enter.push_back(pool[j].i);
                                if(j>=band&&pool[j].i<width)leave.push_back(pool[j].i);
                            }
                            if(enter.size()!=leave.size())throw std::logic_error("look band");
                            for(size_t j=0;j<enter.size();++j)std::swap(candidates[enter[j]],candidates[leave[j]]);
                            stats.look_swaps+=enter.size();
                        }
                    }
                    stats.look_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-stamp).count();
                }
                if(rank_mode)for(size_t j=0;j<width;++j)stats.rank_higher_kept+=candidates[j].h()>cutoff;
                if constexpr(!std::is_same_v<Observer,std::nullptr_t>)observe(depth+1,candidates,width,cutoff);
                stats.dropped+=candidates.size()-width;candidates.resize(width);
            }
            begin=nodes.size();nodes.insert(nodes.end(),candidates.begin(),candidates.end());end=nodes.size();
        }
        return false;
    }
};
}
