#pragma once
#include "pdb.hpp"
#include <chrono>
#include <climits>
#include <sstream>
#include <unordered_map>
#include <random>

namespace p24 {
// Cost-partitioned 12-tile lookahead. The two constituent zero-aware
// six-tile distances are exact for their own relaxations, not for their union.
// The complement is indistinguishable/free; collapse its blank component.
class LargePatternProbe {
    const Pdb& pdb;
    static constexpr uint32_t FULL=(1u<<N)-1;
    std::array<uint32_t,N> adjacency{};
    struct Pattern {
        U64 id=0;
        uint32_t occ=0;
        int md=0,group=0,h=0;
    };
    using Pair=std::array<Pattern,2>;
    uint64_t lookups=0,visits=0;
    uint32_t component(uint32_t occupied,int blank_pos)const{
        uint32_t free=FULL^occupied,reached=1u<<blank_pos,pending=reached;
        if(!(reached&free))throw std::logic_error("large pattern blank overlaps");
        while(pending){
            int p=std::countr_zero(pending);pending&=pending-1;
            uint32_t add=adjacency[p]&free&~reached;reached|=add;pending|=add;
        }
        return reached;
    }
    Pattern initial(const Board& pos,int group){
        Pattern p;p.group=group;
        for(int t:pdb.groups[group]){
            int cell=pos[t];p.id=(p.id<<5)|cell;p.occ|=1u<<cell;p.md+=md(t,cell);
        }
        p.h=pdb.lookup(group,p.id,p.md,pos[BLANK]);++lookups;
        return p;
    }
    int bound(const Pair& pair,int z,int depth){
        ++visits;int base=pair[0].h+pair[1].h;
        if(depth==0||base==0)return base;
        uint32_t free=component(pair[0].occ|pair[1].occ,z);
        int best=INT_MAX;
        for(int i=0;i<2;++i){
            const auto& p=pair[i];const auto& tiles=pdb.groups[p.group];
            for(size_t j=0;j<tiles.size();++j){
                int shift=5*int(tiles.size()-1-j),from=int((p.id>>shift)&31);
                for(uint32_t dst=adjacency[from]&free;dst;dst&=dst-1){
                    int to=std::countr_zero(dst),tile=tiles[j];
                    Pair child=pair;auto& moved=child[i];
                    moved.id=(p.id&~(U64(31)<<shift))|(U64(to)<<shift);
                    moved.occ=p.occ^(1u<<from)^(1u<<to);
                    moved.md=p.md+md(tile,to)-md(tile,from);
                    moved.h=pdb.lookup(p.group,moved.id,moved.md,from);++lookups;
                    // The other group has not moved. Old blank and new blank
                    // are connected in its free space, so its exact zero-aware
                    // lookup is invariant under this zero-cost move.
                    int lower=child[0].h+child[1].h;
                    if(std::abs(lower-base)>1||((lower-base)&1)==0)
                        throw std::logic_error("large pattern base consistency");
                    if(1+lower>=best)continue;
                    int value=1+bound(child,from,depth-1);
                    best=std::min(best,value);
                    if(best==base)return base;
                }
            }
        }
        if(best==INT_MAX||best<base)throw std::logic_error("invalid large pattern backup");
        return best;
    }
public:
    struct Result {int fixed=0,partition1=0,partition2=0,partition3=0,best=0;uint64_t lookups=0,visits=0;};
    explicit LargePatternProbe(const Pdb& p):pdb(p){
        if(!p.zero_mode||p.groups.size()!=4||
           std::any_of(p.groups.begin(),p.groups.end(),[](const auto& g){return g.size()!=6;}))
            throw std::invalid_argument("large-pattern probe needs four exact zero-aware six-tile groups");
        uint32_t used=0;
        for(auto& group:p.groups)for(int t:group){if(t<0||t>=BLANK||(used&(1u<<t)))throw std::invalid_argument("overlapping groups");used|=1u<<t;}
        if(used!=(1u<<BLANK)-1)throw std::invalid_argument("incomplete groups");
        for(int i=0;i<N;++i)for(int m=0;m<4;++m){int j=neighbor(i,m);if(j>=0)adjacency[i]|=1u<<j;}
    }
    Result eval(const Board& b,int depth,bool symmetry=true){
        if(depth<0||depth>3)throw std::invalid_argument("large pattern depth 0..3");
        lookups=visits=0;
        Result out;
        for(int s=0;s<(symmetry?2:1);++s){
            Board pos{};
            for(int i=0;i<N;++i){int t=b[i];pos[s?transpose(t):t]=s?transpose(i):i;}
            std::array<Pattern,4> p{};
            int fixed=0;for(int i=0;i<4;++i){p[i]=initial(pos,i);fixed+=p[i].h;}
            out.fixed=std::max(out.fixed,fixed);
            auto v=[&](int a,int c){return bound(Pair{p[a],p[c]},pos[BLANK],depth);};
            out.partition1=std::max(out.partition1,v(0,1)+v(2,3));
            out.partition2=std::max(out.partition2,v(0,2)+v(1,3));
            out.partition3=std::max(out.partition3,v(0,3)+v(1,2));
        }
        out.best=std::max({out.partition1,out.partition2,out.partition3});
        out.lookups=lookups;out.visits=visits;
        if(out.best<out.fixed)throw std::logic_error("large pattern domination");
        return out;
    }
};
inline void large_pattern_validate(const Heuristic& h){
    if(h.pdbs.size()!=1)throw std::invalid_argument("large-pattern validation requires one partition");
    LargePatternProbe probe(h.pdbs.front());
    // Independent concrete BFS. Exact distance, monotonic depth backup,
    // dominance, parity and one-edge consistency.
    std::unordered_map<Key,int,Hash> seen;
    std::vector<Key> layer{pack(goal())};seen.emplace(layer[0],0);
    size_t checked=0,edges=0;
    for(int d=0;d<=10;++d){
        std::vector<Key> next;
        for(auto k:layer){
            Board b=unpack(k);int z=blank(b);
            auto a=probe.eval(b,1,h.symmetry),c=probe.eval(b,2,h.symmetry);
            if(a.best>d||c.best>d||c.best<a.best||((d-c.best)&1)||std::max(c.best,line_conflict(b))>d)
                throw std::logic_error("large pattern BFS bound");
            ++checked;
            for(int m=0;m<4;++m){
                int q=neighbor(z,m);if(q<0)continue;
                std::swap(b[z],b[q]);auto x=probe.eval(b,2,h.symmetry);
                if(std::abs(x.best-c.best)>1)throw std::logic_error("large pattern BFS edge consistency");
                if(d<10){auto ck=pack(b);if(seen.emplace(ck,d+1).second)next.push_back(ck);}
                std::swap(b[z],b[q]);++edges;
            }
        }
        layer.swap(next);
    }
    // Harder states: check consistency and monotonicity along a deterministic walk.
    std::mt19937 rng(20261207);Board b=goal();
    auto previous=probe.eval(b,2,h.symmetry);
    size_t random_edges=0;
    for(int i=0;i<10000;++i){
        int z=blank(b),q=neighbor(z,rng()%4);if(q<0)continue;
        std::swap(b[z],b[q]);auto a=probe.eval(b,1,h.symmetry),c=probe.eval(b,2,h.symmetry);
        if(c.best<a.best||std::abs(c.best-previous.best)>1||((c.best-manhattan(b))&1))
            throw std::logic_error("large pattern random bound");
        previous=c;++random_edges;
    }
    std::cout<<"PASS large pattern states="<<checked<<" edges="<<edges<<" random_edges="<<random_edges<<'\n';
}
inline void large_pattern_audit(const Heuristic& h,const std::string& corpus){
    if(h.pdbs.size()!=1)throw std::invalid_argument("large-pattern audit requires one partition");
    LargePatternProbe probe(h.pdbs.front());std::ifstream input(corpus);
    if(!input)throw std::runtime_error("missing large pattern corpus");
    std::cout<<"case,known_optimal,fixed,probe1,probe2,probe3,pairing01,pairing02,pairing03,lookups1,lookups2,lookups3,visits1,visits2,visits3,us1,us2,us3\n";
    std::string line;
    while(std::getline(input,line)){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream row(line);int id,d;Board b{};
        if(!(row>>id>>d))throw std::runtime_error("bad probe row");
        for(auto& t:b){int x;if(!(row>>x)||x<0||x>=N)throw std::runtime_error("bad probe board");t=uint8_t(x);}
        if(!solvable(b))throw std::runtime_error("bad probe parity");
        int fixed=h(b);std::array<LargePatternProbe::Result,3> r{};
        std::array<double,3> us{};std::array<int,3> bounds{};
        for(int j=0;j<3;++j){
            auto start=std::chrono::steady_clock::now();r[j]=probe.eval(b,j+1,h.symmetry);
            us[j]=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
            bounds[j]=std::max(fixed,r[j].best);
            if((j&&bounds[j]<bounds[j-1])||(d>=0&&bounds[j]>d))throw std::logic_error("probe audit bound");
        }
        std::cout<<id<<','<<d<<','<<fixed;
        for(int v:bounds)std::cout<<','<<v;
        std::cout<<','<<r[2].partition1<<','<<r[2].partition2<<','<<r[2].partition3;
        for(auto x:r)std::cout<<','<<x.lookups;
        for(auto x:r)std::cout<<','<<x.visits;
        for(auto x:us)std::cout<<','<<x;
        std::cout<<'\n';
    }
}
}
