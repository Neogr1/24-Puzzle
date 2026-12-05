#pragma once
#include "pdb.hpp"
namespace p24 {
// One mutable evaluator per search traversal. No extra state in stored A* nodes.
class IncrementalHeuristic {
    struct Pattern {
        const Pdb* pdb;
        std::array<int,N> group{}, shift{};
        std::array<std::array<U64,6>,2> ids{};
        std::array<std::array<int,6>,2> values{};
        std::array<int,2> sums{};
        explicit Pattern(const Pdb& p):pdb(&p) {
            for(size_t g=0;g<p.groups.size();++g)
                for(size_t i=0;i<p.groups[g].size();++i){int t=p.groups[g][i];group[t]=g;shift[t]=5*(p.groups[g].size()-1-i);}
        }
        int lookup(int s,int g) const {return pdb->tables[g][rank(ids[s][g],pdb->groups[g].size())];}
        void move(int s,int tile,int from,int to){int g=group[tile];ids[s][g]+=U64(to-from)<<shift[tile];int v=lookup(s,g);sums[s]+=v-values[s][g];values[s][g]=v;}
    };
    bool symmetry;
    int md_sum=0, conflict_sum=0;
    std::array<int,10> conflicts{};
    std::vector<Pattern> patterns;
    static int conflict(const Board& b,int axis,int line){
        int lis[5],len=0,n=0;
        for(int j=0;j<5;++j){int t=b[axis?j*5+line:line*5+j];if(t==BLANK||(axis?t%5:t/5)!=line)continue;
            int target=axis?t/5:t%5;auto it=std::lower_bound(lis,lis+len,target);if(it==lis+len)++len;*it=target;++n;}
        return 2*(n-len);
    }
    void refresh(const Board& b,int axis,int line){int i=5*axis+line;int v=conflict(b,axis,line);conflict_sum+=v-conflicts[i];conflicts[i]=v;}
public:
    explicit IncrementalHeuristic(const Heuristic& h):symmetry(h.symmetry){patterns.reserve(h.pdbs.size());for(const auto& p:h.pdbs)patterns.emplace_back(p);}
    void reset(const Board& b){
        md_sum=manhattan(b);conflict_sum=0;conflicts.fill(0);
        for(int a=0;a<2;++a)for(int l=0;l<5;++l)refresh(b,a,l);
        for(auto& p:patterns){p.ids={};p.sums={};for(int pos=0;pos<N;++pos){int t=b[pos];if(t==BLANK)continue;p.ids[0][p.group[t]]|=U64(pos)<<p.shift[t];if(symmetry){int tt=transpose(t);p.ids[1][p.group[tt]]|=U64(transpose(pos))<<p.shift[tt];}}
            for(int s=0;s<(symmetry?2:1);++s)for(size_t g=0;g<p.pdb->groups.size();++g){p.values[s][g]=p.lookup(s,g);p.sums[s]+=p.values[s][g];}}
    }
    // Board must already reflect the move. Undo calls the same method with reversed positions.
    void move(const Board& b,int tile,int from,int to){
        md_sum+=md(tile,to)-md(tile,from);
        refresh(b,0,from/5);if(from/5!=to/5)refresh(b,0,to/5);
        refresh(b,1,from%5);if(from%5!=to%5)refresh(b,1,to%5);
        for(auto& p:patterns){p.move(0,tile,from,to);if(symmetry)p.move(1,transpose(tile),transpose(from),transpose(to));}
    }
    // A* siblings share the parent cache; compute a child without modifying it.
    int after(const Board& b,int tile,int from,int to) const {
        int v=md_sum+md(tile,to)-md(tile,from)+conflict_sum;
        auto delta=[&](int axis,int line){return conflict(b,axis,line)-conflicts[5*axis+line];};
        v+=delta(0,from/5);if(from/5!=to/5)v+=delta(0,to/5);
        v+=delta(1,from%5);if(from%5!=to%5)v+=delta(1,to%5);
        for(const auto& p:patterns){for(int s=0;s<(symmetry?2:1);++s){int t=s?transpose(tile):tile;int a=s?transpose(from):from,c=s?transpose(to):to;int g=p.group[t];U64 id=p.ids[s][g]+(U64(c-a)<<p.shift[t]);int d=p.pdb->tables[g][rank(id,p.pdb->groups[g].size())];v=std::max(v,p.sums[s]-p.values[s][g]+d);}}
        return v;
    }
    int value() const {int v=md_sum+conflict_sum;for(auto& p:patterns){v=std::max(v,p.sums[0]);if(symmetry)v=std::max(v,p.sums[1]);}return v;}
};
}
