#pragma once
#include "incremental.hpp"
#include "beam_chain_rank.hpp"
#include "sequence_refinement.hpp"
#include <chrono>
#include <limits>
#include <queue>
namespace p24::srs {
// A search node is a prefix of a proposed direction sequence. At fixed
// depth and blank position, horizontal count determines all four used counts.
struct BudgetNode {
    Key key; uint32_t parent; uint16_t h, horizontal, rank;
    uint8_t z, move;
    uint16_t axis_h=0,axis_v=0;
};
struct BudgetStats {
    uint64_t expanded=0,legal=0,inverse=0,duplicate=0,axis_pruned=0,bound=0,enqueued=0,dropped=0,passes=0,layers=0,improvements=0;
    size_t peak_records=0;
    uint64_t soft_ranked=0,soft_outside=0,axis_reserved=0,axis_diverse_layers=0;
};
using Axis = std::array<int,2>; // horizontal, vertical
inline int axis_line(const Board& b,int axis,int line){
    int lis[5],n=0,len=0;
    for(int j=0;j<5;++j){
        int p=axis==0?j*5+line:line*5+j,t=b[p];
        if(t==BLANK||(axis==0?t%5:t/5)!=line)continue;
        int v=axis==0?t/5:t%5;auto it=std::lower_bound(lis,lis+len,v);
        if(it==lis+len)++len;*it=v;++n;
    }
    return 2*(n-len);
}
inline Axis axis_bound(const Board& b){
    Axis a{};
    for(int p=0;p<N;++p)if(b[p]!=BLANK){
        a[0]+=std::abs(p%5-b[p]%5);a[1]+=std::abs(p/5-b[p]/5);
    }
    for(int k=0;k<2;++k)for(int l=0;l<5;++l)a[k]+=axis_line(b,k,l);
    return a;
}
// Horizontal move changes horizontal MD and column conflicts only.
// Same-row order is unchanged by swapping a tile with the blank.
inline Axis axis_after(Board& b,int z,int q,int m,Axis a){
    int k=m/2,t=b[q],line=k==0?t%5:t/5;
    int old=k==0?q%5:q/5,now=k==0?z%5:z/5;
    a[k]+=std::abs(now-line)-std::abs(old-line);
    if(old==line||now==line){
        a[k]-=axis_line(b,k,line);std::swap(b[z],b[q]);
        a[k]+=axis_line(b,k,line);std::swap(b[z],b[q]);
    }
    return a;
}
inline uint64_t budget_mix(uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
inline std::string budget_path(const std::vector<BudgetNode>& ns,uint32_t id){
    std::string p;for(;ns[id].parent!=UINT32_MAX;id=ns[id].parent)p+=LABEL[ns[id].move];
    std::reverse(p.begin(),p.end());return p;
}
// A cap is an allowance, not an obligation to consume all moves.
// Incomplete beam failures never increase a certified lower bound.
inline bool budget_pass(const Board& start,const Heuristic& h,size_t width,int total,int horizontal,bool constrained,uint64_t salt,Clock::time_point deadline,std::string& best,bool& found,BudgetStats& s,bool carry=false,int spread=0,double soft=0,unsigned diversity=0){
    ++s.passes;if(start==goal()){best.clear();found=true;return true;}
    if(width<1||width>32768||total<0||total>180)throw std::invalid_argument("budget pass");
    if(constrained&&(horizontal<0||horizontal>total))throw std::invalid_argument("axis budget");
    const int vertical=total-horizontal;
    const int hcap=horizontal+spread,vcap=vertical+spread;
    IncrementalHeuristic inc(h);std::vector<BudgetNode> ns,cs;ns.reserve(width*32+1);cs.reserve(width*4);
    size_t slots_n=1;while(slots_n<width*8)slots_n*=2;std::vector<uint32_t> slots(slots_n,UINT32_MAX);
    ns.push_back({pack(start),UINT32_MAX,uint16_t(h(start)),0,0,uint8_t(blank(start)),255});
    if((constrained&&carry)||soft>0||diversity){auto a=axis_bound(start);ns[0].axis_h=uint16_t(a[0]);ns[0].axis_v=uint16_t(a[1]);}
    auto target=pack(goal());size_t begin=0,end=1;
    for(int depth=0;depth<total&&begin<end;++depth){
        if(Clock::now()>=deadline)return false;
        ++s.layers;cs.clear();std::fill(slots.begin(),slots.end(),UINT32_MAX);
        for(size_t i=begin;i<end;++i){
            if((s.expanded&127)==0&&Clock::now()>=deadline)return false;
            auto n=ns[i];if(depth+n.h>total)continue;
            Board b=unpack(n.key);inc.reset(b);auto a=(constrained||soft>0||diversity)?(carry?Axis{n.axis_h,n.axis_v}:axis_bound(b)):Axis{};double sum=chain_sum(b,5);++s.expanded;
            for(int m=0;m<4;++m){
                int q=neighbor(n.z,m);if(q<0)continue;++s.legal;
                if(n.move!=255&&m==(n.move^1)){++s.inverse;continue;}
                int used=n.horizontal+(m<2),vused=depth+1-used;
                Axis next{};
                if(constrained||soft>0||diversity){
                    next=axis_after(b,n.z,q,m,a);
                    if(constrained&&(used+next[0]>hcap||vused+next[1]>vcap)){++s.axis_pruned;continue;}
                }
                int tile=b[q];Key k=moved_key(n.key,n.z,q,tile);
                uint16_t key_h=constrained?uint16_t(used):0;
                size_t slot=(Hash{}(k)^budget_mix(key_h))&(slots_n-1);
                while(slots[slot]!=UINT32_MAX&&(cs[slots[slot]].key!=k||(constrained&&cs[slots[slot]].horizontal!=key_h)))slot=(slot+1)&(slots_n-1);
                if(slots[slot]!=UINT32_MAX){++s.duplicate;continue;}
                int lc=0;std::swap(b[n.z],b[q]);int hv=inc.after(b,tile,q,n.z,&lc);std::swap(b[n.z],b[q]);
                if(depth+1+hv>total){++s.bound;continue;}
                ++s.enqueued;
                if(k==target){
                    auto p=budget_path(ns,uint32_t(i))+LABEL[m];
                    if(!replay(start,p)||int(p.size())>total||(found&&p.size()>=best.size()))throw std::logic_error("budget witness");
                    if(constrained){auto cnt=counts(p);if(cnt[0]+cnt[1]>hcap||cnt[2]+cnt[3]>vcap)throw std::logic_error("budget exceeded");}
                    best=std::move(p);found=true;++s.improvements;
                    return true;
                }
                const auto& tab=chain_tiles[1];
                double score=std::max(0.,chain_base(sum+tab[tile][n.z]-tab[tile][q],inc.child_md(tile,q,n.z),lc,hv,q));
                if(soft>0){
                    // An interval of possible total H counts derived from
                    // prefix use and remaining directional lower bounds.
                    int lo=used+next[0],hi=total-vused-next[1];
                    if(lo>hi)throw std::logic_error("axis interval");
                    int outside=std::max({0,lo-horizontal,horizontal-hi});
                    score+=soft*outside;++s.soft_ranked;s.soft_outside+=outside>0;
                }
                unsigned rank=rank_v2_quantize(std::min(127.98,score));
                slots[slot]=uint32_t(cs.size());cs.push_back({k,uint32_t(i),uint16_t(hv),uint16_t(used),uint16_t(rank),uint8_t(q),uint8_t(m),uint16_t(next[0]),uint16_t(next[1])});
            }
        }
        s.peak_records=std::max(s.peak_records,ns.size()+cs.size());
        if(cs.size()>width){
            auto better=[&](const BudgetNode& a,const BudgetNode& b){
                if(a.h!=b.h)return a.h<b.h;if(a.rank!=b.rank)return a.rank<b.rank;
                auto x=budget_mix(a.key.lo^budget_mix(a.key.hi^salt)),y=budget_mix(b.key.lo^budget_mix(b.key.hi^salt));
                if(x!=y)return x<y;if(a.key.lo!=b.key.lo)return a.key.lo<b.key.lo;if(a.key.hi!=b.key.hi)return a.key.hi<b.key.hi;
                return a.horizontal<b.horizontal;
            };
            if(!diversity){
                std::nth_element(cs.begin(),cs.begin()+width,cs.end(),better);
                s.dropped+=cs.size()-width;cs.resize(width);
            }else{
                // Preserve the same h histogram. Reserve only part of the
                // equal-h cutoff for underrepresented feasible H intervals.
                std::array<size_t,512> counts{};
                for(const auto& n:cs){if(n.h>=counts.size())throw std::logic_error("h range");++counts[n.h];}
                size_t before=0;unsigned cutoff=0;
                while(before+counts[cutoff]<width){before+=counts[cutoff];++cutoff;}
                const size_t reserve=std::min(width/diversity,width-before);
                const size_t core=width-reserve,old_size=cs.size();
                std::nth_element(cs.begin(),cs.begin()+core,cs.end(),better);
                constexpr size_t bins=91;
                auto bin=[&](const BudgetNode& n){
                    int lo=n.horizontal+n.axis_h,hi=total-(depth+1-n.horizontal)-n.axis_v;
                    if(lo>hi||lo<0||hi>180)throw std::logic_error("axis diversity interval");
                    return size_t((lo+hi)/4);
                };
                std::array<size_t,bins> freq{};
                std::array<std::vector<size_t>,bins> tails;
                for(size_t j=0;j<core;++j)if(cs[j].h==cutoff)++freq[bin(cs[j])];
                for(size_t j=core;j<cs.size();++j)if(cs[j].h==cutoff)tails[bin(cs[j])].push_back(j);
                using Entry=std::pair<size_t,size_t>;
                std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> heap;
                for(size_t k=0;k<bins;++k)if(!tails[k].empty())heap.emplace(freq[k],k);
                std::vector<BudgetNode> extra;extra.reserve(reserve);
                while(extra.size()<reserve){
                    if(heap.empty())throw std::logic_error("axis diversity quota");
                    auto [n,k]=heap.top();heap.pop();
                    extra.push_back(cs[tails[k].back()]);tails[k].pop_back();
                    if(!tails[k].empty())heap.emplace(n+1,k);
                }
                cs.resize(core);cs.insert(cs.end(),extra.begin(),extra.end());
                s.dropped+=old_size-width;s.axis_reserved+=reserve;s.axis_diverse_layers+=reserve>0;
            }
        }
        begin=ns.size();ns.insert(ns.end(),cs.begin(),cs.end());end=ns.size();
    }
    return false;
}
inline int axis_split(int total,Axis root,unsigned attempt){
    int pairs=(total-root[0]-root[1])/2;
    if(pairs<0)throw std::logic_error("negative budget");
    int center=int(std::lround(double(pairs)*root[0]/std::max(1,root[0]+root[1])));
    std::vector<int> splits{center};
    for(int d=1;int(splits.size())<=pairs;++d){if(center+d<=pairs)splits.push_back(center+d);if(center-d>=0)splits.push_back(center-d);}
    return root[0]+2*splits[attempt%splits.size()];
}
inline void budget_solve(const Board& b,const Heuristic& h,bool constrained,Clock::time_point deadline,std::string& path,bool& found,BudgetStats& st){
    auto c=directional_lower(b);Axis root{c[0]+c[1],c[2]+c[3]};
    int lower=std::max(h(b),root[0]+root[1]);
    if((lower-manhattan(b))&1)++lower;
    int target=std::min(180,lower+24);unsigned split=0;
    std::array<size_t,4> widths{512,2048,8192,32768};
    for(unsigned pass=0;Clock::now()<deadline&&(!found||int(path.size())>lower);++pass){
        if(found)target=int(path.size())-2;
        if(target<lower)break;
        int horizontal=axis_split(target,root,split++);
        size_t width=widths[std::min<size_t>(pass,widths.size()-1)];
        bool improved=budget_pass(b,h,width,target,horizontal,constrained,0x24c0ffeeULL+pass*0x9e3779b97f4a7c15ULL,deadline,path,found,st);
        if(improved)split=0;
        else if(!found&&pass%3==2&&target+4<=180)target+=4;
    }
}

// Matched scheduling: unrestricted first solution, then a shorter total
// cap; every third pass is unconstrained. Axis range is optional.
inline void adaptive_budget_solve(const Board& b,const Heuristic& h,int mode,Clock::time_point deadline,std::string& path,bool& found,BudgetStats& st){
    auto c=directional_lower(b);Axis root{c[0]+c[1],c[2]+c[3]};
    int lower=std::max(h(b),root[0]+root[1]);
    if((lower-manhattan(b))&1)++lower;
    int total=180-((180-lower)&1);unsigned split=0;
    std::array<size_t,4> widths{512,2048,8192,32768};
    for(unsigned pass=0;Clock::now()<deadline&&(!found||int(path.size())>lower);++pass){
        if(found)total=int(path.size())-2;
        if(total<lower)break;
        bool constrained=mode>0&&mode<=3&&found&&pass%3!=2;
        double soft=mode>=4&&mode<=5&&found&&pass%3!=2?(mode==4?.25:1.):0.;
        unsigned diversity=mode>=6&&found&&pass%3!=2?(mode==6?32u:8u):0u;
        int horizontal=axis_split(total,root,split);
        if(constrained||soft>0)++split;
        bool improved=budget_pass(b,h,widths[std::min<size_t>(pass,widths.size()-1)],total,horizontal,constrained,0x24c0ffeeULL+pass*0x9e3779b97f4a7c15ULL,deadline,path,found,st,mode>=2,mode==3?4:0,soft,diversity);
        if(improved)split=0;
    }
}
}
