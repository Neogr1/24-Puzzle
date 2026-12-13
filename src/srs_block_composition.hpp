#pragma once
#include "srs_budget_beam.hpp"
#include <unordered_set>
namespace p24::srs {
struct Block {
    std::array<uint8_t,5> dst{},src{};
    uint8_t changed=0,z=0,horiz=0,len=0,first=0,last=0;
    uint16_t code=0;
    Board apply(const Board& b) const{
        Board out=b;
        for(unsigned i=0;i<changed;++i)out[dst[i]]=b[src[i]];
        return out;
    }
    int md_delta(const Board& b)const{
        int d=0;
        for(unsigned j=0;j<changed;++j){int t=b[src[j]];if(t!=BLANK)d+=md(dst[j],t)-md(src[j],t);}
        return d;
    }
    std::string text()const{
        std::string p;for(unsigned j=0;j<len;++j)p+=LABEL[(code>>(2*j))&3];
        return p;
    }
};
// Position permutations are independent of tile identities. Precompute
// every legal non-reversing block up to four moves, once per blank position.
inline const auto block_table=[]{
    std::array<std::array<std::vector<Block>,5>,N> tab;
    for(int root=0;root<N;++root){
        Board perm=goal();
        auto dfs=[&](auto&& self,int z,int prev,int depth,int hor,uint16_t code)->void{
            if(depth){
                Block x;x.z=z;x.horiz=hor;x.len=depth;x.code=code;x.first=code&3;x.last=prev;
                for(int p=0;p<N;++p)if(perm[p]!=p){
                    if(x.changed>=5)throw std::logic_error("block support");
                    x.dst[x.changed]=p;x.src[x.changed++]=perm[p];
                }
                tab[root][depth].push_back(x);
            }
            if(depth==4)return;
            for(int m=0;m<4;++m){
                if(prev>=0&&m==(prev^1))continue;
                int q=neighbor(z,m);if(q<0)continue;std::swap(perm[z],perm[q]);
                self(self,q,m,depth+1,hor+(m<2),uint16_t(code|(m<<(2*depth))));
                std::swap(perm[z],perm[q]);
            }
        };
        dfs(dfs,root,-1,0,0,0);
    }
    return tab;
}();
struct BlockNode{Key key;uint32_t parent;uint16_t h,used,rank,code;uint8_t z,last,len;};
struct BlockKey{Key key;uint16_t used;bool operator==(const BlockKey&)const=default;};
struct BlockHash{size_t operator()(const BlockKey& k)const{return Hash{}(k.key)^budget_mix(k.used);}};
inline std::string block_path(const std::vector<BlockNode>& ns,uint32_t id,const Block& x){
    std::string p=x.text();
    std::reverse(p.begin(),p.end());
    for(;ns[id].parent!=UINT32_MAX;id=ns[id].parent){
        auto n=ns[id];for(int j=n.len-1;j>=0;--j)p+=LABEL[(n.code>>(2*j))&3];
    }
    std::reverse(p.begin(),p.end());return p;
}
inline bool block_pass(const Board& start,const Heuristic& h,size_t width,int total,int horizontal,bool constrained,unsigned stride,uint64_t salt,Clock::time_point deadline,std::string& best,bool& found,BudgetStats& s,unsigned shortlist=0){
    ++s.passes;
    if(start==goal()){best.clear();found=true;return true;}
    if(!width||width>32768||stride<1||stride>4||total<0||total>180)throw std::invalid_argument("block pass");
    const int vertical=total-horizontal;
    std::vector<BlockNode> ns,cs;ns.reserve(width*32+1);cs.reserve(width*16);
    std::unordered_set<BlockKey,BlockHash> seen;seen.reserve(width*16);
    ns.push_back({pack(start),UINT32_MAX,uint16_t(h(start)),0,0,0,uint8_t(blank(start)),255,0});
    const Key target=pack(goal());size_t begin=0,end=1;
    for(int depth=0;depth<total&&begin<end;){
        if(Clock::now()>=deadline)return false;
        unsigned len=std::min(stride,unsigned(total-depth));
        ++s.layers;cs.clear();seen.clear();
        for(size_t i=begin;i<end;++i){
            if((s.expanded&31)==0&&Clock::now()>=deadline)return false;
            const auto n=ns[i];if(depth+n.h>total)continue;
            Board b=unpack(n.key);++s.expanded;
            // Detect solutions that finish within a block as well as at its boundary.
            for(unsigned k=1;k<=len;++k){
                if(k<len&&n.h>k)continue;
                const auto& blocks=block_table[n.z][k];
                // Cheap permutation MD delta first. Filter impossible immediate
                // inverse / axis usage before selection; never omit a possible goal.
                std::array<std::pair<int,unsigned>,108> choices{};
                size_t selected=0;
                if(shortlist&&k==len&&n.h>int(k)){
                    for(unsigned j=0;j<blocks.size();++j){
                        const auto& x=blocks[j];
                        if(n.last!=255&&x.first==(n.last^1)){++s.legal;++s.inverse;continue;}
                        int used=n.used+x.horiz,vused=depth+int(k)-used;
                        if(constrained&&(used>horizontal||vused>vertical)){++s.legal;++s.axis_pruned;continue;}
                        if(selected==choices.size())throw std::logic_error("block shortlist capacity");
                        choices[selected++]={x.md_delta(b),j};
                    }
                    if(selected>shortlist){
                        std::nth_element(choices.begin(),choices.begin()+shortlist,choices.begin()+selected,[&](auto a,auto v){
                            if(a.first!=v.first)return a.first<v.first;
                            return budget_mix(blocks[a.second].code^salt)<budget_mix(blocks[v.second].code^salt);
                        });
                        s.legal+=selected-shortlist;s.screened+=selected-shortlist;selected=shortlist;
                    }
                }
                const bool filtered=shortlist&&k==len&&n.h>int(k);
                for(size_t j=0;j<(filtered?selected:blocks.size());++j){
                    const auto& x=blocks[filtered?choices[j].second:j];
                    ++s.legal;
                    if(n.last!=255&&x.first==(n.last^1)){++s.inverse;continue;}
                    int used=n.used+x.horiz,vused=depth+int(k)-used;
                    if(constrained&&(used>horizontal||vused>vertical)){++s.axis_pruned;continue;}
                    auto child=x.apply(b);
                    if(k<len){
                        if(child!=goal()){++s.bound;continue;}
                    }else if(constrained){
                        auto a=axis_bound(child);
                        if(used+a[0]>horizontal||vused+a[1]>vertical){++s.axis_pruned;continue;}
                    }
                    auto key=pack(child);
                    BlockKey dk{key,uint16_t(constrained?used:0)};
                    if(seen.contains(dk)){++s.duplicate;continue;}
                    int hv=h(child);
                    if(depth+int(k)+hv>total){++s.bound;continue;}
                    ++s.enqueued;
                    if(key==target){
                        auto p=block_path(ns,uint32_t(i),x);
                        if(!replay(start,p)||int(p.size())!=depth+int(k)||int(p.size())>total||(found&&p.size()>=best.size()))throw std::logic_error("block witness");
                        if(constrained){auto cnt=counts(p);if(cnt[0]+cnt[1]>horizontal||cnt[2]+cnt[3]>vertical)throw std::logic_error("block budget");}
                        best=std::move(p);found=true;++s.improvements;return true;
                    }
                    if(k!=len)throw std::logic_error("partial block");
                    seen.insert(dk);
                    auto rank=rank_v2_quantize(std::max(0.,chain_base(chain_sum(child,5),manhattan(child),line_conflict(child),hv,x.z)));
                    cs.push_back({key,uint32_t(i),uint16_t(hv),uint16_t(used),uint16_t(rank),x.code,x.z,x.last,x.len});
                }
            }
        }
        s.peak_records=std::max(s.peak_records,ns.size()+cs.size());
        if(cs.size()>width){
            auto better=[&](const BlockNode& a,const BlockNode& b){
                if(a.h!=b.h)return a.h<b.h;if(a.rank!=b.rank)return a.rank<b.rank;
                auto x=budget_mix(a.key.lo^budget_mix(a.key.hi^salt)),y=budget_mix(b.key.lo^budget_mix(b.key.hi^salt));
                if(x!=y)return x<y;if(a.key.lo!=b.key.lo)return a.key.lo<b.key.lo;if(a.key.hi!=b.key.hi)return a.key.hi<b.key.hi;
                return a.used<b.used;
            };
            std::nth_element(cs.begin(),cs.begin()+width,cs.end(),better);s.dropped+=cs.size()-width;cs.resize(width);
        }
        begin=ns.size();ns.insert(ns.end(),cs.begin(),cs.end());end=ns.size();depth+=len;
    }
    return false;
}
inline void block_solve(const Board& b,const Heuristic& h,unsigned stride,Clock::time_point deadline,std::string& p,bool& found,BudgetStats& st,unsigned shortlist=0){
    auto c=directional_lower(b);Axis root{c[0]+c[1],c[2]+c[3]};
    int lower=std::max(h(b),root[0]+root[1]);if((lower-manhattan(b))&1)++lower;
    // Wide initial allowance, no axis restriction until a solution exists.
    // Thereafter enumerate direction pairs; periodically run unconstrained
    // to avoid losing all remaining time to an unfortunate fixed split.
    int total=180-((180-lower)&1);unsigned split=0;
    std::array<size_t,4> widths{512,2048,8192,16384};
    for(unsigned pass=0;Clock::now()<deadline&&(!found||int(p.size())>lower);++pass){
        if(found)total=int(p.size())-2;
        if(total<lower)break;
        bool constrained=found&&pass%3!=2;
        int horizontal=axis_split(total,root,split);
        if(constrained)++split;
        bool improved=block_pass(b,h,widths[std::min<size_t>(pass,widths.size()-1)],total,horizontal,constrained,stride,0x24c0ffeeULL+pass*0x9e3779b97f4a7c15ULL,deadline,p,found,st,shortlist);
        if(improved)split=0;
    }
}
}
