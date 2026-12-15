#pragma once
#include "pdb.hpp"
#include "reverse_corner.hpp"
#include "reverse_integer_cover.hpp"
#include "reverse_axis_integer_cover.hpp"
#include <chrono>
#include <map>
namespace p24::reverse_residual {
// All values are in EXTRA MOVE PAIRS above each actual tile's MD.
// For a group G from shifted target c, reverse-normalized PDB supplies
// D_G(c,goal). For any path from b to goal, prepend the inverse bridge
// c->b: D_G(c,goal) <= bridge_G + moves_G(b,goal).
// Thus the per-group residual after subtracting bridge_G and MD_G(b)
// is admissible, even when different shifted partitions overlap.
struct Constraint {uint32_t mask;int pairs;};
struct Value {
    int base=0, scalar=0, group=0, disjoint=0, fractional=0, integer=0;
    uint64_t integer_visits=0,integer_unknown=0;
    int axis_integer=0,axis_inversion=0;
    uint64_t axis_visits=0,axis_unknown=0,axis_ns=0,inv_visits=0,inv_unknown=0,inv_ns=0;
    uint64_t constraints=0, lookups=0, cover_visits=0;
};
inline int packing(const std::vector<Constraint>& sorted,uint64_t& visits){
    int best=0;
    auto dfs=[&](auto&& self,size_t i,uint32_t used,int sum,int left)->void{
        ++visits;best=std::max(best,sum);
        if(!left)return;
        for(;i<sorted.size();++i){
            auto a=sorted[i];
            if(sum+left*a.pairs<=best)break;
            if(!(used&a.mask))self(self,i+1,used|a.mask,sum+a.pairs,left-1);
        }
    };
    dfs(dfs,0,0,0,4);return best;
}
// Construct certified fractional dual solutions with exact integer
// capacities, no floating-point LP or uncertified rounding.
// If sum weights on each tile <= denominator, ceil(weighted demand /
// denominator) is a valid lower bound on total integer extra pairs.
inline int fractional(const std::vector<Constraint>& rows){
    int best=0;
    for(int den:{2,3,4})for(int offset=0;offset<std::min<int>(8,rows.size());++offset){
        std::array<int,24> capacity;capacity.fill(den);int weighted=0;
        auto use=[&](const Constraint& r,int cap){
            int w=cap;
            for(uint32_t x=r.mask;x;x&=x-1)w=std::min(w,capacity[std::countr_zero(x)]);
            for(uint32_t x=r.mask;x;x&=x-1)capacity[std::countr_zero(x)]-=w;
            weighted+=w*r.pairs;
        };
        // Seed one unit on a different group, then round-robin one unit
        // per group so overlap may be exploited rather than only packing.
        use(rows[offset],1);
        for(int pass=0;pass<den;++pass)
            for(size_t i=0;i<rows.size();++i)use(rows[(i+offset)%rows.size()],1);
        for(int x:capacity)if(x<0)throw std::logic_error("dual capacity");
        best=std::max(best,(weighted+den-1)/den);
    }
    return best;
}
struct Evaluator {
    const Pdb& pdb;
    explicit Evaluator(const Pdb& p):pdb(p){
        if(!p.zero_mode||p.groups!=partition("6666"))throw std::invalid_argument("requires exact zero-aware 6666");
    }
    Value eval(const Board& b,bool all_corners,const std::array<int,25>* witness_cost=nullptr,const std::array<int,48>* axis_witness=nullptr)const{
        Value out;
        const int md0=manhattan(b),lc=line_conflict(b),z=blank(b);
        Board pos{};for(int i=0;i<N;++i)pos[b[i]]=i;
        std::map<uint32_t,int> unique;
        auto add=[&](uint32_t mask,int moves){
            if(std::popcount(mask)!=6||(mask>>BLANK))throw std::logic_error("actual tile group");
            int md_g=0,actual=0;
            for(uint32_t x=mask;x;x&=x-1){int t=std::countr_zero(x);md_g+=md(pos[t],t);if(witness_cost)actual+=(*witness_cost)[t];}
            // The total moves of each tile have its Manhattan parity.
            int demand=std::max(0,(moves-md_g+1)/2);
            if(witness_cost&&md_g+2*demand>actual)throw std::logic_error("per-group witness violation");
            auto& v=unique[mask];v=std::max(v,demand);return md_g+2*demand;
        };
        out.base=lc;
        for(int s=0;s<2;++s){
            int sum=0;
            for(size_t g=0;g<pdb.groups.size();++g){
                U64 id=0;int d=0;uint32_t mask=0;
                for(int label:pdb.groups[g]){
                    int t=s?transpose(label):label,at=s?transpose(pos[t]):pos[t];
                    id=(id<<5)|at;d+=md(label,at);mask|=1u<<t;
                }
                int v=pdb.lookup(g,id,d,s?transpose(z):z);++out.lookups;
                sum+=add(mask,v);
            }
            out.base=std::max(out.base,sum);
        }
        out.scalar=out.group=out.base;
        int near=100;for(int corner:{0,4,20,24})near=std::min(near,md(z,corner));
        for(int corner:{0,4,20,24}){
            int cost=md(z,corner);
            if(!all_corners&&cost!=near)continue;
            Board previous{};
            for(bool horizontal_first:{true,false}){
                auto c=b;std::array<int,25> bridge{};
                auto axis=[&](bool horizontal){
                    while((horizontal?blank(c)%5:blank(c)/5)!=(horizontal?corner%5:corner/5)){
                        int at=blank(c);
                        int m=horizontal?(at%5<corner%5?1:0):(at/5<corner/5?3:2);
                        int q=neighbor(at,m);++bridge[c[q]];reverse_corner::step(c,m);
                    }
                };
                axis(horizontal_first);axis(!horizontal_first);
                if(!horizontal_first&&c==previous)continue;
                previous=c;
                auto rp=reverse_corner::normalize(c);
                Board inv_label{},rp_pos{};
                for(int i=0;i<N;++i){
                    inv_label[reverse_corner::rotate(i,rp.rotation)]=c[i];
                    rp_pos[rp.board[i]]=i;
                }
                int raw_max=line_conflict(rp.board);
                for(int s=0;s<2;++s){
                    int raw=0,corrected=0;
                    for(size_t g=0;g<pdb.groups.size();++g){
                        U64 id=0;int d=0,penalty=0;uint32_t mask=0;
                        for(int label:pdb.groups[g]){
                            int t=s?transpose(label):label,at=s?transpose(rp_pos[t]):rp_pos[t];
                            int actual=inv_label[t];id=(id<<5)|at;d+=md(label,at);
                            mask|=1u<<actual;penalty+=bridge[actual];
                        }
                        int v=pdb.lookup(g,id,d,s?transpose(rp_pos[BLANK]):rp_pos[BLANK]);++out.lookups;
                        raw+=v;corrected+=add(mask,v-penalty);
                    }
                    raw_max=std::max(raw_max,raw);
                    out.group=std::max(out.group,corrected);
                }
                out.scalar=std::max(out.scalar,raw_max-cost);
            }
        }
        out.group=std::max(out.group,out.scalar);
        std::vector<Constraint> rows;
        for(auto [m,d]:unique)if(d>0)rows.push_back({m,d});
        std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a.pairs!=b.pairs?a.pairs>b.pairs:a.mask<b.mask;});
        out.constraints=rows.size();
        out.disjoint=std::max(out.group,md0+2*packing(rows,out.cover_visits));
        out.fractional=std::max(out.disjoint,md0+2*fractional(rows));
        out.integer=out.fractional;
        // Add independent row/column conflict constraints. A reversed
        // pair in its shared goal line forces at least one of its tiles
        // to spend a perpendicular detour pair. Whole-line LIS removal
        // yields the corresponding stronger cardinality constraint.
        if(all_corners){
            std::map<uint32_t,int> demands;
            for(auto r:rows)demands[r.mask]=r.pairs;
            for(int axis=0;axis<2;++axis)for(int l=0;l<5;++l){
                int tiles[5],seq[5],n=0,len=0;uint32_t mask=0;
                for(int j=0;j<5;++j){
                    int t=b[axis?5*j+l:5*l+j];
                    if(t==BLANK||(axis?t%5:t/5)!=l)continue;
                    tiles[n++]=t;mask|=1u<<t;
                    auto it=std::lower_bound(seq,seq+len,t);if(it==seq+len)++len;*it=t;
                }
                if(n>len)demands[mask]=std::max(demands[mask],n-len);
                for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)if(tiles[i]>tiles[j]){
                    uint32_t m=(1u<<tiles[i])|(1u<<tiles[j]);demands[m]=std::max(demands[m],1);
                }
            }
            std::vector<IntegerCover::Row> input;
            for(auto [m,d]:demands)if(d>0){
                if(witness_cost){
                    int actual=0;for(uint32_t x=m;x;x&=x-1){
                        int t=std::countr_zero(x);
                        actual+=((*witness_cost)[t]-md(pos[t],t))/2;
                    }
                    if(actual<d)throw std::logic_error("integer witness constraint");
                }
                input.push_back({m,d});
            }
            IntegerCover proof(std::move(input));
            int budget=(out.fractional-md0)/2;
            // Even a capped proof is safe: only exhaustive infeasibility
            // increases the bound. Limit work to at most two extra pairs.
            for(int round=0;round<2;++round){
                auto status=proof.check(budget,5000);
                out.integer_visits+=proof.visits;
                if(status==IntegerCover::Status::unknown){++out.integer_unknown;break;}
                if(status==IntegerCover::Status::feasible)break;
                ++budget;out.integer=md0+2*budget;
            }
        }
        out.axis_integer=out.axis_inversion=out.integer;
        if(all_corners){
            // Low 24 bits: vertical pairs; high 24: horizontal pairs.
            // A group total constrains both, but a row inversion requires
            // vertical movement and a column inversion horizontal movement.
            using C=AxisIntegerCover;
            using Clock=std::chrono::steady_clock;
            auto stamp=Clock::now();
            std::map<uint64_t,int> demands;
            auto add_axis=[&](uint64_t mask,int demand){
                if(demand<=0)return;
                if(axis_witness){
                    int actual=0;
                    for(uint64_t x=mask;x;x&=x-1){
                        int bit=std::countr_zero(x),t=bit%24;
                        int d=bit<24?std::abs(pos[t]/5-t/5):std::abs(pos[t]%5-t%5);
                        int extra=(*axis_witness)[bit]-d;
                        if(extra<0||(extra&1))throw std::logic_error("axis witness parity");
                        actual+=extra/2;
                    }
                    if(actual<demand)throw std::logic_error("axis witness constraint");
                }
                demands[mask]=std::max(demands[mask],demand);
            };
            for(auto r:rows)add_axis(uint64_t(r.mask)|(uint64_t(r.mask)<<24),r.pairs);
            for(int axis=0;axis<2;++axis)for(int l=0;l<5;++l){
                int tiles[5],seq[5],n=0,len=0;uint64_t mask=0;
                for(int j=0;j<5;++j){
                    int t=b[axis?5*j+l:5*l+j];
                    if(t==BLANK||(axis?t%5:t/5)!=l)continue;
                    tiles[n++]=t;mask|=uint64_t(1)<<(t+24*axis);
                    auto it=std::lower_bound(seq,seq+len,t);if(it==seq+len)++len;*it=t;
                }
                add_axis(mask,n-len);
                for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)if(tiles[i]>tiles[j])
                    add_axis((uint64_t(1)<<(tiles[i]+24*axis))|(uint64_t(1)<<(tiles[j]+24*axis)),1);
            }
            auto prove=[&](int bound,uint64_t& visits,uint64_t& unknown){
                std::vector<C::Row> input;
                for(auto [m,d]:demands)input.push_back({m,d});
                C proof(std::move(input));
                int budget=(bound-md0)/2;
                for(int round=0;round<2;++round){
                    auto status=proof.check(budget,5000);visits+=proof.visits;
                    if(status==C::Status::unknown){++unknown;break;}
                    if(status==C::Status::feasible)break;
                    ++budget;bound=md0+2*budget;
                }
                return bound;
            };
            out.axis_integer=prove(out.integer,out.axis_visits,out.axis_unknown);
            auto after=Clock::now();out.axis_ns=std::chrono::duration_cast<std::chrono::nanoseconds>(after-stamp).count();
            // In the row-major order of any tile subset, a horizontal
            // move cannot change relative order; a vertical move can
            // cross at most four numbered positions. Transpose for H.
            // Therefore every subset supplies a directional move lower bound.
            auto inversions=[&](uint32_t mask,int axis){
                int inv=0,md_axis=0;uint32_t seen=0;
                for(int p=0;p<N;++p){
                    int at=axis?transpose(p):p,t=b[at];
                    if(t==BLANK||!(mask&(1u<<t)))continue;
                    int label=axis?transpose(t):t;
                    inv+=std::popcount(seen&~((1u<<(label+1))-1));
                    seen|=1u<<label;
                    md_axis+=std::abs(p/5-label/5);
                }
                int bound=(inv+3)/4;
                add_axis(uint64_t(mask)<<(24*axis),std::max(0,(bound-md_axis+1)/2));
            };
            // All original and transformed PDB groups, including zero residual.
            for(auto [mask,demand]:unique){(void)demand;inversions(mask,0);inversions(mask,1);}
            inversions((1u<<24)-1,0);inversions((1u<<24)-1,1);
            out.axis_inversion=prove(out.axis_integer,out.inv_visits,out.inv_unknown);
            out.inv_ns=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-after).count();
        }
        return out;
    }
};
}
