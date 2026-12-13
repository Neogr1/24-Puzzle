#pragma once
#include "pdb.hpp"
#include "line_codes.hpp"
namespace p24 {
// One mutable evaluator per search traversal. No extra state in stored A* nodes.
class IncrementalHeuristic {
    struct Pattern {
        const Pdb* pdb;
        bool track_md;
        std::array<int,N> group{}, shift{};
        std::array<std::array<U64,6>,2> ids{};
        std::array<std::array<int,6>,2> values{}, md_values{};
        std::array<int,2> sums{};
        explicit Pattern(const Pdb& p,bool dynamic):pdb(&p),track_md(p.packed_mode||dynamic) {
            for(size_t g=0;g<p.groups.size();++g)
                for(size_t i=0;i<p.groups[g].size();++i){int t=p.groups[g][i];group[t]=g;shift[t]=5*(p.groups[g].size()-1-i);}
        }
        int lookup(int s,int g,int blank) const {return pdb->lookup(g,ids[s][g],md_values[s][g],blank);}
        void move(int s,int tile,int from,int to){int g=group[tile];ids[s][g]+=U64(to-from)<<shift[tile];if(track_md)md_values[s][g]+=md(tile,to)-md(tile,from);int v=lookup(s,g,from);sums[s]+=v-values[s][g];values[s][g]=v;}
    };
    bool symmetry,lazy_partitions,fast_lines,dynamic_partitions;
    const DynamicCover* cover;
    const p24fusion::FastFusion5* fusion;
    bool fusion_winners;
    mutable bool winners_ready=false;
    mutable p24fusion::FastFusion5::Prepared prepared;
    const Heuristic* mixed_source;
    int mixed_value=0;
    LineCodes line_codes;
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
    explicit IncrementalHeuristic(const Heuristic& h):symmetry(h.symmetry),lazy_partitions(h.lazy_partitions),fast_lines(h.fast_lines),dynamic_partitions(h.dynamic_partitions),cover(&h.dynamic_cover),fusion(h.line_fusion?&h.fusion:nullptr),fusion_winners(h.fusion_winners),mixed_source(h.dual_mixed?&h:nullptr){if(mixed_source)return;patterns.reserve(h.pdbs.size());for(const auto& p:h.pdbs)patterns.emplace_back(p,dynamic_partitions||fusion);}
    void reset(const Board& b){
        winners_ready=false;
        md_sum=manhattan(b);conflict_sum=0;conflicts.fill(0);
        if(fast_lines){line_codes.reset(b);conflict_sum=line_codes.value();}
        else for(int a=0;a<2;++a)for(int l=0;l<5;++l)refresh(b,a,l);
        if(mixed_source){mixed_value=mixed_source->dual_mixed_bound(b);return;}
        int z=blank(b);
        for(auto& p:patterns){p.ids={};p.sums={};p.md_values={};for(int pos=0;pos<N;++pos){int t=b[pos];if(t==BLANK)continue;p.ids[0][p.group[t]]|=U64(pos)<<p.shift[t];if(p.track_md)p.md_values[0][p.group[t]]+=md(t,pos);if(symmetry){int tt=transpose(t);p.ids[1][p.group[tt]]|=U64(transpose(pos))<<p.shift[tt];if(p.track_md)p.md_values[1][p.group[tt]]+=md(tt,transpose(pos));}}
            for(int s=0;s<(symmetry?2:1);++s)for(size_t g=0;g<p.pdb->groups.size();++g){p.values[s][g]=p.lookup(s,g,s?transpose(z):z);p.sums[s]+=p.values[s][g];}}
    }
    // Board must already reflect the move. Undo calls the same method with reversed positions.
    void move(const Board& b,int tile,int from,int to){
        winners_ready=false;
        md_sum+=md(tile,to)-md(tile,from);
        if(fast_lines){line_codes.move(tile,from,to);conflict_sum=line_codes.value();}
        else{refresh(b,0,from/5);if(from/5!=to/5)refresh(b,0,to/5);
        refresh(b,1,from%5);if(from%5!=to%5)refresh(b,1,to%5);}
        if(mixed_source){mixed_value=mixed_source->dual_mixed_bound(b);return;}
        for(auto& p:patterns){p.move(0,tile,from,to);if(symmetry)p.move(1,transpose(tile),transpose(from),transpose(to));}
    }
    // A* siblings share the parent cache; compute a child without modifying it.
    int child_md(int tile,int from,int to) const {return md_sum+md(tile,to)-md(tile,from);}
    int after(const Board& b,int tile,int from,int to,int* child_lc=nullptr) const {
        if(child_lc&&fusion&&fusion_winners)throw std::logic_error("child LC feature incompatible with fusion winners");
        if(fusion&&fusion_winners){
            const auto& p=patterns[0];
            if(!winners_ready){
                std::array<int,8> values{};for(int s=0;s<2;++s)for(int j=0;j<4;++j)values[s*4+j]=p.values[s][j]-p.md_values[s][j];
                prepared=fusion->prepare(line_codes.raw(),conflict_sum,values);winners_ready=true;
            }
            int delta=md(tile,to)-md(tile,from);
            int g0=p.group[tile],g1=p.group[transpose(tile)]+4;
            auto get=[&](int s){int t=s?transpose(tile):tile,a=s?transpose(from):from,c=s?transpose(to):to,g=p.group[t];
                int d=p.md_values[s][g]+delta;U64 id=p.ids[s][g]+(U64(c-a)<<p.shift[t]);
                return p.pdb->lookup(g,id,d,a)-d-(p.values[s][g]-p.md_values[s][g]);};
            return md_sum+prepared.best+fusion->child_delta(prepared,line_codes.raw(),line_codes.after_codes(tile,from,to),delta,g0,g1,get);
        }
        int v=md_sum+md(tile,to)-md(tile,from);
        if(fast_lines)v+=line_codes.after(tile,from,to);
        else{
            v+=conflict_sum;
            auto delta=[&](int axis,int line){return conflict(b,axis,line)-conflicts[5*axis+line];};
            v+=delta(0,from/5);if(from/5!=to/5)v+=delta(0,to/5);
            v+=delta(1,from%5);if(from%5!=to%5)v+=delta(1,to%5);
        }
        if(child_lc)*child_lc=v;
        if(mixed_source)return std::max(v,mixed_source->dual_mixed_bound(b));
        if(fusion){
            const auto& p=patterns[0];std::array<int,8> values{};
            for(int s=0;s<2;++s){int t=s?transpose(tile):tile,a=s?transpose(from):from,c=s?transpose(to):to,g=p.group[t];
                int d=p.md_values[s][g]+md(t,c)-md(t,a);U64 id=p.ids[s][g]+(U64(c-a)<<p.shift[t]);
                for(int j=0;j<4;++j)values[s*4+j]=p.values[s][j]-p.md_values[s][j];
                values[s*4+g]=p.pdb->lookup(g,id,d,a)-d;
            }
            int m=md_sum+md(tile,to)-md(tile,from);
            return m+fusion->residual(line_codes.after_codes(tile,from,to),v-m,values);
        }
        if(dynamic_partitions){
            DynamicCover::Values values{};size_t offset=0;
            for(const auto& p:patterns)for(int s=0;s<2;++s){
                int t=s?transpose(tile):tile,a=s?transpose(from):from,c=s?transpose(to):to;
                int g=p.group[t],distance=p.md_values[s][g]+md(t,c)-md(t,a);
                U64 id=p.ids[s][g]+(U64(c-a)<<p.shift[t]);
                for(int j=0;j<4;++j)values[offset+j]=p.values[s][j]-p.md_values[s][j];
                values[offset+g]=p.pdb->lookup(g,id,distance,a)-distance;
                offset+=4;
            }
            return std::max(v,md_sum+md(tile,to)-md(tile,from)+cover->residual(values));
        }
        // Exact zero-aware additive sums change by at most one per legal move.
        // A lower bound on the maximum is enough to discard noncompetitive sums.
        // Do not apply this to blank-independent PDBs.
        if(lazy_partitions)for(const auto& p:patterns)if(p.pdb->zero_mode)
            for(int s=0;s<(symmetry?2:1);++s)v=std::max(v,p.sums[s]-1);
        for(const auto& p:patterns){for(int s=0;s<(symmetry?2:1);++s){
            if(lazy_partitions&&p.pdb->zero_mode&&p.sums[s]+1<=v)continue;
            int t=s?transpose(tile):tile;int a=s?transpose(from):from,c=s?transpose(to):to;int g=p.group[t];U64 id=p.ids[s][g]+(U64(c-a)<<p.shift[t]);int distance=p.md_values[s][g];if(p.pdb->packed_mode)distance+=md(t,c)-md(t,a);int d=p.pdb->lookup(g,id,distance,a);v=std::max(v,p.sums[s]-p.values[s][g]+d);}}
        return v;
    }
    // Exact first-partition group distances at the current parent.
    // Used only for diversity, never as a new lower bound.
    std::array<int,4> vector4() const {
        if(patterns.empty()||patterns[0].pdb->groups.size()!=4)throw std::logic_error("vector requires four groups");
        const auto& v=patterns[0].values[0];
        return {v[0],v[1],v[2],v[3]};
    }
    int value() const {
        int v=md_sum+conflict_sum;
        if(mixed_source)return std::max(v,mixed_value);
        if(fusion){const auto& p=patterns[0];std::array<int,8> values{};for(int s=0;s<2;++s)for(int j=0;j<4;++j)values[s*4+j]=p.values[s][j]-p.md_values[s][j];return md_sum+fusion->residual(line_codes.raw(),conflict_sum,values);}
        if(dynamic_partitions){
            DynamicCover::Values values{};size_t offset=0;
            for(const auto& p:patterns)for(int s=0;s<2;++s)for(int g=0;g<4;++g)
                values[offset++]=p.values[s][g]-p.md_values[s][g];
            return std::max(v,md_sum+cover->residual(values));
        }
        for(auto& p:patterns){v=std::max(v,p.sums[0]);if(symmetry)v=std::max(v,p.sums[1]);}return v;
    }
};
}
