#pragma once
#include "pdb.hpp"
#include <chrono>
#include <climits>
#include <unordered_map>

namespace p24 {
// Per-input exact large-pattern solve, followed by cheap admissible tracking.
// No global 12-tile table. A fixed-size failure TT is discarded after setup.
class RootPatternTracker {
public:
    using Clock=std::chrono::steady_clock;
    struct Projection {U64 id=0;uint32_t occ=0;};
    using Projections=std::array<Projection,2>;
private:
    const Pdb& pdb;
    static constexpr uint32_t FULL=(1u<<N)-1;
    static constexpr U64 MASK=(U64(1)<<30)-1;
    std::array<uint32_t,N> adj{};
    std::array<std::array<int,2>,2> groups{};
    std::array<int,N> owner{},shift{};
    std::array<int,2> root_lower{};
    // Keyed by the ordered positions; component membership makes lookup exact.
    struct Witness{uint32_t component;int distance;};
    std::array<std::unordered_map<U64,std::vector<Witness>>,2> witness;
    struct State {Projection p;int z;std::array<int,2> md,h;};
    struct Entry {Key key{};int bound=-1;};
    struct Step {State state;int h;};
    enum class Status {found,exhausted,timeout};
    std::vector<Entry> tt;
    std::vector<State> trail,solution;
    uint64_t attempts=0;
    uint32_t component(uint32_t occ,int z)const{
        uint32_t free=FULL^occ,reached=1u<<z,pending=reached;
        if(!(free&reached))throw std::logic_error("root pattern blank overlaps");
        while(pending){int p=std::countr_zero(pending);pending&=pending-1;
            uint32_t add=adj[p]&free&~reached;reached|=add;pending|=add;}
        return reached;
    }
    State state(const Board& b,int side)const{
        auto p=project(b);State s{p[side],blank(b),{},{}};
        for(int j=0;j<2;++j){
            U64 id=(s.p.id>>(30*(1-j)))&MASK;
            const auto& tiles=pdb.groups[groups[side][j]];
            for(int i=0;i<6;++i)s.md[j]+=md(tiles[i],int((id>>(5*(5-i)))&31));
            s.h[j]=pdb.lookup(groups[side][j],id,s.md[j],s.z);
        }
        return s;
    }
    bool goal_state(const State& s,uint32_t free)const{
        return s.h[0]+s.h[1]==0&&(free&(1u<<BLANK));
    }
    Status dfs(int side,const State& s,int remaining,Clock::time_point deadline){
        if((attempts++&127)==0&&Clock::now()>=deadline)return Status::timeout;
        int h=s.h[0]+s.h[1];
        if(h>remaining)return Status::exhausted;
        uint32_t free=component(s.p.occ,s.z);
        if(goal_state(s,free)){solution=trail;return Status::found;}
        if(!remaining)return Status::exhausted;
        Key k{s.p.id,uint64_t(free)};
        auto& e=tt[Hash{}(k)&(tt.size()-1)];
        if(e.bound>=remaining&&e.key==k)return Status::exhausted;
        ++expanded;
        // Up to four incident blank edges per tracked tile. No path-dependent
        // pruning: a fully exhausted state is reusable in any context.
        std::array<Step,48> children{};int n=0;
        for(int j=0;j<2;++j){
            int g=groups[side][j];
            for(int i=0;i<6;++i){
                int bit=30*(1-j)+5*(5-i),from=int((s.p.id>>bit)&31),tile=pdb.groups[g][i];
                for(uint32_t dst=adj[from]&free;dst;dst&=dst-1){
                    int to=std::countr_zero(dst);State child=s;child.z=from;
                    child.p.id^=U64(from^to)<<bit;child.p.occ^=(1u<<from)|(1u<<to);
                    child.md[j]+=md(tile,to)-md(tile,from);
                    child.h[j]=pdb.lookup(g,(child.p.id>>(30*(1-j)))&MASK,child.md[j],from);
                    int hv=child.h[0]+child.h[1];
                    if(hv>=remaining)continue;
                    children[n++]={child,hv};
                }
            }
        }
        std::stable_sort(children.begin(),children.begin()+n,[](const Step& a,const Step& b){return a.h<b.h;});
        for(int i=0;i<n;++i){
            trail.push_back(children[i].state);
            auto st=dfs(side,children[i].state,remaining-1,deadline);
            trail.pop_back();
            if(st!=Status::exhausted)return st;
        }
        if(!(e.key==k)||e.bound<remaining)e={k,remaining};
        return Status::exhausted;
    }
    void initialize(const Board& b,int side,Clock::time_point deadline,size_t cache_slots){
        State s=state(b,side);int lower=s.h[0]+s.h[1];
        root_lower[side]=lower;
        // Root PDB sum already carries the exact parity. Every exhausted
        // threshold raises the certified lower bound by two.
        tt.assign(cache_slots,Entry{});attempts=0;trail={s};
        for(int bound=lower;bound<=250&&Clock::now()<deadline;bound+=2){
            auto st=dfs(side,s,bound,deadline);
            if(st==Status::timeout)break;
            if(st==Status::found){
                int d=int(solution.size())-1;
                if(d!=bound)throw std::logic_error("root pattern optimum threshold mismatch");
                root_lower[side]=d;++exact_groups;
                for(size_t i=0;i<solution.size();++i){
                    const auto& x=solution[i];witness[side][x.p.id].push_back({component(x.p.occ,x.z),d-int(i)});
                }
                break;
            }
            root_lower[side]=bound+2;
        }
        trail.clear();solution.clear();
    }
public:
    uint64_t expanded=0;
    int exact_groups=0;
    mutable uint64_t hits=0;
    double seconds=0;
    RootPatternTracker(const Board& b,const Pdb& p,int pairing,Clock::time_point deadline,size_t cap):pdb(p){
        auto start=Clock::now();
        if(!p.zero_mode||p.groups.size()!=4||std::any_of(p.groups.begin(),p.groups.end(),[](const auto& g){return g.size()!=6;}))
            throw std::invalid_argument("root tracking requires exact zero-aware 6666 PDB");
        if(pairing<0||pairing>2)throw std::invalid_argument("root pairing must be 0..2");
        static constexpr int pairs[3][4]={{0,1,2,3},{0,2,1,3},{0,3,1,2}};
        owner.fill(-1);
        for(int side=0;side<2;++side)for(int j=0;j<2;++j){
            int g=pairs[pairing][2*side+j];groups[side][j]=g;
            for(int i=0;i<6;++i){
                int t=p.groups[g][i];if(t<0||t>=BLANK||owner[t]>=0)throw std::invalid_argument("invalid root grouping");
                owner[t]=side;shift[t]=30*(1-j)+5*(5-i);
            }
        }
        for(int t=0;t<BLANK;++t)if(owner[t]<0)throw std::invalid_argument("incomplete root grouping");
        for(int i=0;i<N;++i)for(int m=0;m<4;++m){int q=neighbor(i,m);if(q>=0)adj[i]|=1u<<q;}
        size_t slots=1;while(slots<65536&&slots<=cap/2)slots*=2;
        auto middle=start+(deadline-start)/2;
        initialize(b,0,middle,slots);
        initialize(b,1,deadline,slots);
        std::vector<Entry>().swap(tt);
        seconds=std::chrono::duration<double>(Clock::now()-start).count();
    }
    Projections project(const Board& b)const{
        Projections p{};
        for(int cell=0;cell<N;++cell){int t=b[cell];if(t==BLANK)continue;int side=owner[t];
            p[side].id|=U64(cell)<<shift[t];p[side].occ|=1u<<cell;}
        return p;
    }
    static int sum(uint16_t x){return (x&255)+(x>>8);}
    uint16_t root()const{return uint16_t(root_lower[0]|(root_lower[1]<<8));}
    uint16_t after(uint16_t old,const Projections& parent,int tile,int from,int to)const{
        int side=owner[tile],bit=8*side;
        int lower=(old>>bit)&255;
        // An edge costs 1 for its own group, 0 for the complement. Distance
        // parity flips; if lower=0, the new distance is at least one.
        lower=std::abs(lower-1);
        U64 id=parent[side].id^(U64(from^to)<<shift[tile]);
        auto it=witness[side].find(id);
        if(it!=witness[side].end()){
            for(const auto& entry:it->second)if(entry.component&(1u<<from)){
                if(entry.distance<lower)throw std::logic_error("tracked lower exceeds exact witness");
                lower=entry.distance;++hits;break;
            }
        }
        return uint16_t((old&~(255u<<bit))|(unsigned(lower)<<bit));
    }
};
}
