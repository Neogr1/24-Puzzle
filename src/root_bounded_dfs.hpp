#pragma once
#include "incremental.hpp"
#include <chrono>
#include <vector>
#include <limits>
#include <algorithm>
#include <string>
namespace p24 {
// One bounded reachability query from a fixed root. The table is reset on
// every run. A visit is a best depth, never a reusable proof of exhaustion.
class RootBoundedDFS {
public:
    using Clock=std::chrono::steady_clock;
    enum class Status {found, exhausted, deadline};
private:
    struct Entry { Key key; uint32_t depth=UINT32_MAX; };
    struct Group { U64 id=0; int md0=0, value=0; };
    struct State {
        Group groups[2][4]{};
        int sums[2]{},md0=0;
        LineCodes lines;
    };
    struct Child {
        int m,p,tile,h,secondary;
        Key key;
        Group changed[2];
    };
    const Heuristic& h;
    const Pdb& pdb;
    // Bit 0 reverses the final move order. Bit 1 prefers the smaller
    // secondary PDB estimate. Neither changes the admissible bound.
    const int ordering;
    int first_move[N]{};

    bool before(const Child& a,const Child& b) const {
        if(a.h!=b.h)return a.h<b.h;
        if(ordering>=4 && first_move[a.tile]!=first_move[b.tile])
            return ordering==4 ? first_move[a.tile]<first_move[b.tile] : first_move[a.tile]>first_move[b.tile];
        if(a.secondary!=b.secondary)return a.secondary<b.secondary;
        return (ordering<4 && (ordering&1))?a.m>b.m:a.m<b.m;
    }
    const Board start;
    Board board;
    int group[25]{},shift[25]{};
    std::vector<Entry> tt;
    std::string current_path,answer;
    uint64_t visits=0,nodes=0,prunes=0,evaluations_=0,lookups_=0,used=0;
    Clock::time_point deadline;
    uint64_t cap=UINT64_MAX;
    bool fresh=true;
    State init() const {
        State s{};s.lines.reset(board);s.md0=manhattan(board);
        int z=blank(board);
        for(int a=0;a<2;++a){
            for(int p=0;p<N;++p)if(board[p]!=BLANK){
                int t=a?transpose(board[p]):board[p], q=a?transpose(p):p;
                auto& x=s.groups[a][group[t]];x.id|=U64(q)<<shift[t];x.md0+=md(q,t);
            }
            for(int j=0;j<4;++j){
                auto& x=s.groups[a][j];x.value=pdb.lookup(j,x.id,x.md0,a?transpose(z):z);s.sums[a]+=x.value;
            }
        }
        if(std::max({s.md0+s.lines.value(),s.sums[0],s.sums[1]})!=h(board))throw std::logic_error("root mismatch");
        return s;
    }
    // Store each surviving child's two changed pattern values. Descent and
    // restoration use stack copies, avoiding all repeated PDB queries.
    bool evaluate(const State& s,Child& c,int z,int limit){
        ++evaluations_;
        int delta=md(c.tile,z)-md(c.tile,c.p);
        int v=s.md0+delta+s.lines.after(c.tile,c.p,z);
        if(v>limit)return false;
        c.secondary=std::numeric_limits<int>::max();
        int first=s.sums[1]>s.sums[0];
        for(int k=0;k<2;++k){
            int a=first^k,t=a?transpose(c.tile):c.tile;
            int q=a?transpose(c.p):c.p,b=a?transpose(z):z,j=group[t];
            auto& y=c.changed[a];auto& old=s.groups[a][j];
            y.id=old.id+(U64(b-q)<<shift[t]);y.md0=old.md0+delta;
            ++lookups_;y.value=pdb.lookup(j,y.id,y.md0,q);
            int estimate=s.sums[a]+y.value-old.value;
            if(ordering&2)c.secondary=std::min(c.secondary,estimate);
            v=std::max(v,estimate);
            if(v>limit)return false;
        }
        c.h=v;return true;
    }
    static State descend(const State& parent,const Child& c,int z,const int* groups){
        State next=parent;next.md0+=md(c.tile,z)-md(c.tile,c.p);next.lines.move(c.tile,c.p,z);
        for(int a=0;a<2;++a){
            auto& old=next.groups[a][groups[a?transpose(c.tile):c.tile]];
            next.sums[a]+=c.changed[a].value-old.value;old=c.changed[a];
        }
        return next;
    }
    bool record_prefix=false;
    std::string prefix_data;
    int probe_mode=0,probe_depth=4,probe_bits=2;
    uint64_t probes=0,branch_nodes[4]{};
    std::string root_order;
    // Count continuations with small f. Two extra moves reduce weight by 2^probe_bits.
    // No table access or exclusion based on this score.
    int64_t scout(const State& s,int z,int prev,int rem,int depth,int base,int hv){
        if(!depth||!s.md0)return int64_t{1}<<std::clamp((base-hv)*probe_bits/2,0,32);
        if(nodes>=cap||Clock::now()>=deadline)return -1;
        ++nodes;++probes;
        int64_t total=0;
        for(int m=0;m<4;m++){
            if(m==(prev^1))continue;
            int p=neighbor(z,m);if(p<0)continue;
            Child c{};c.m=m;c.p=p;c.tile=board[p];
            if(!evaluate(s,c,z,rem-1))continue;
            auto next=descend(s,c,z,group);
            std::swap(board[z],board[p]);
            auto sub=scout(next,p,m,rem-1,depth-1,base,c.h);
            std::swap(board[z],board[p]);
            if(sub<0)return -1;
            total+=sub;
        }
        return total;
    }
    // A suspended stack is its ordered frontier of unexplored siblings.
    // At yield, each not-yet-entered subtree saves its own board and path.
    struct Work {State state;Key key;Board b;std::string path;int z,prev;};
    std::vector<Work> pending;
    uint64_t stop_at=0,quantum=0,turns=0;
    int boost=1;
    bool splitting=false;
    template<bool Sliced=false>
    Status visit(const State& s,Key key,int z,int prev,int g,int bound){
        if(nodes>=cap||((visits++&255)==0&&Clock::now()>=deadline))return Status::deadline;
        if(!s.md0&&board==goal()){answer=current_path;return Status::found;}
        if constexpr(Sliced){
            if(splitting ? g==2 : nodes>=stop_at){
                pending.push_back({s,key,board,current_path,z,prev});
                // Local return only. The scheduler still owns this obligation.
                return Status::exhausted;
            }
        }
        // Exact-key dominance only. In a failed complete traversal, every
        // reached shortest prefix has an expansion at no greater depth.
        // The only skipped inverse points to an even shallower prefix.
        auto& e=tt[Hash{}(key)&(tt.size()-1)];
        if(e.depth<=unsigned(g)&&e.key==key){++prunes;return Status::exhausted;}
        if(e.depth==UINT32_MAX)++used;
        e={key,unsigned(g)};++nodes;
        Child children[4];int count=0;
        for(int m=0;m<4;++m){
            if(prev>=0&&m==(prev^1))continue;
            int p=neighbor(z,m);if(p<0)continue;
            Child& c=children[count];c.m=m;c.p=p;c.tile=board[p];
            if(!evaluate(s,c,z,bound-g-1))continue;
            c.key=moved_key(key,z,p,c.tile);++count;
        }
        for(int i=1;i<count;++i){auto c=children[i];int j=i;
            while(j&&before(c,children[j-1])){children[j]=children[j-1];--j;}children[j]=c;}
        int64_t score[4]{};
        if(g<8&&probe_mode&&count>1){
            int base=children[0].h+probe_depth+2;
            for(int i=0;i<count;i++){
                auto& c=children[i];
                auto next=descend(s,c,z,group);
                std::swap(board[z],board[c.p]);
                score[c.m]=scout(next,c.p,c.m,bound-g-1,probe_depth,base,c.h);
                std::swap(board[z],board[c.p]);
                if(score[c.m]<0)return Status::deadline;
            }
            // Low contrast: leave the entire local baseline order intact.
            int64_t high=-1,runner=-1;
            for(int i=0;i<count;i++){
                auto v=score[children[i].m];
                if(v>high){runner=high;high=v;}
                else if(v>runner)runner=v;
            }
            bool change=probe_mode!=4||high>=2*runner;
            auto rank=[&](const Child& c){
                auto v=score[c.m];
                if(probe_mode==3)return v?v:std::numeric_limits<int64_t>::max();
                return -v;
            };
            for(int i=1;i<count;i++){
                int j=i;auto c=children[i];
                while(change && j && (probe_mode!=1||children[j-1].h==c.h) &&
                      rank(c)<rank(children[j-1])){
                    children[j]=children[j-1];--j;
                }
                children[j]=c;
            }
        }
        if(g<5&&record_prefix){
            prefix_data+=current_path+"=";
            for(int i=0;i<count;i++){
                auto& c=children[i];
                prefix_data+=LABEL[c.m]+std::to_string(c.h)+"/"+std::to_string(score[c.m])+"|";
            }
            prefix_data+=";";
        }
        if(!g)for(int i=0;i<count;i++)root_order+=LABEL[children[i].m];
        for(int i=0;i<count;++i){
            auto& c=children[i];
            uint64_t prior=nodes;
            auto next=descend(s,c,z,group);
            std::swap(board[z],board[c.p]);current_path+=LABEL[c.m];
            auto st=visit<Sliced>(next,c.key,c.p,c.m,g+1,bound);
            if(g<5&&record_prefix)prefix_data+=current_path+"#"+std::to_string(nodes-prior)+";";
            if(!g)branch_nodes[c.m]+=nodes-prior;
            current_path.pop_back();std::swap(board[z],board[c.p]);
            if(st!=Status::exhausted)return st;
        }
        return Status::exhausted;
    }
public:
    RootBoundedDFS(const Board& b,const Heuristic& h_,size_t slots,int order=0,const std::string& seed={}):h(h_),pdb(h_.pdbs.at(0)),ordering(order),start(b),board(b),tt(slots){
        if(order<0||order>5||!slots||(slots&(slots-1))||h.pdbs.size()!=1||!h.symmetry||!pdb.zero_mode||!pdb.packed_mode||
           pdb.groups!=partition("6666")||h.line_fusion||h.dynamic_partitions||h.dual_mixed)
            throw std::invalid_argument("requires symmetric packed zero-aware 6666");
        if(order>=4){
            if(!replay(start,seed))throw std::invalid_argument("invalid incumbent");
            std::fill_n(first_move,N,std::numeric_limits<int>::max());
            Board copy=start;int z=blank(copy),step=0;
            for(char label:seed){
                int m=int(std::find(LABEL,LABEL+4,label)-LABEL),p=neighbor(z,m);
                int t=copy[p];first_move[t]=std::min(first_move[t],step++);
                std::swap(copy[z],copy[p]);z=p;
            }
        }
        for(int j=0;j<4;++j)for(int k=0;k<6;++k){
            int t=pdb.groups[j][k];group[t]=j;shift[t]=5*(5-k);}
    }
    // In a single query every admitted table entry is either expanded
    // fully or represented by pending work. Never certify on interruption.
    void slices(uint64_t size,int factor=1){
        if(!size||size>1000000000||factor<1||factor>32)throw std::invalid_argument("slice");
        quantum=size;boost=factor;
    }
    uint64_t slices_run()const{return turns;}
private:
    Status schedule(const State& root,int bound){
        pending.clear();turns=0;splitting=true;
        auto result=visit<true>(root,pack(start),blank(start),-1,0,bound);
        splitting=false;
        if(result!=Status::exhausted)return result;
        std::vector<std::vector<Work>> queues;
        for(auto& w:pending){
            queues.emplace_back();queues.back().push_back(std::move(w));
        }
        pending.clear();
        bool more=true;
        while(more){
            more=false;
            for(size_t i=0;i<queues.size();++i){
                auto& q=queues[i];
                if(q.empty())continue;
                ++turns;
                stop_at=nodes+quantum*(i==0?boost:1);
                while(!q.empty()&&nodes<stop_at){
                    auto w=std::move(q.back());q.pop_back();
                    board=w.b;current_path=std::move(w.path);
                    int g=int(current_path.size());
                    auto st=visit<true>(w.state,w.key,w.z,w.prev,g,bound);
                    board=start;current_path.clear();
                    if(st!=Status::exhausted)return st;
                    // Unwinding yielded children in DFS order. Pop first next.
                    for(auto it=pending.rbegin();it!=pending.rend();++it)
                        q.push_back(std::move(*it));
                    pending.clear();
                }
                more|=!q.empty();
            }
        }
        return Status::exhausted;
    }
public:
    void trace_prefixes(){record_prefix=true;}
    const std::string& prefixes()const{return prefix_data;}
    void set_probe(int mode,int depth=4,int bits=2){
        if(depth<2||depth>6||bits<1||bits>4)throw std::invalid_argument("invalid scout parameters");
        probe_depth=depth;probe_bits=bits;
        if(mode<0||mode>4)throw std::invalid_argument("bad probe mode");
        probe_mode=mode;
    }
    uint64_t probe_nodes()const{return probes;}
    uint64_t branch(int m)const{return branch_nodes[m];}
    const std::string& first_order()const{return root_order;}
    Status run(int bound,Clock::time_point end,uint64_t max_nodes=UINT64_MAX){
        if(bound<0||bound>512)throw std::invalid_argument("bad bound");
        prefix_data.clear();root_order.clear();std::fill_n(branch_nodes,4,0);
        deadline=end;answer.clear();current_path.clear();visits=0;cap=max_nodes;used=0;
        if(!fresh)std::fill(tt.begin(),tt.end(),Entry{});
        fresh=false;
        if(Clock::now()>=deadline)return Status::deadline;
        if(h(start)>bound)return Status::exhausted;
        auto s=init();auto status=quantum?schedule(s,bound):visit(s,pack(start),blank(start),-1,0,bound);
        if(board!=start||!current_path.empty()||(status==Status::found&&(!replay(start,answer)||int(answer.size())>bound)))
            throw std::logic_error("bad DFS witness or restoration");
        return status;
    }
    void audit_walk(int steps){
        auto s=init();int z=blank(board);uint64_t seed=0x24abcde;
        for(int i=0;i<steps;++i){
            Child legal[4];int n=0;
            for(int m=0;m<4;++m){
                int p=neighbor(z,m);if(p<0)continue;
                auto& c=legal[n++];c.m=m;c.p=p;c.tile=board[p];
                auto b=board;std::swap(b[z],b[p]);int ref=h(b);
                if(!evaluate(s,c,z,512)||c.h!=ref||evaluate(s,c,z,ref-1)||!evaluate(s,c,z,ref))
                    throw std::logic_error("child bound mismatch");
            }
            seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;
            auto& c=legal[seed%n];s=descend(s,c,z,group);std::swap(board[z],board[c.p]);z=c.p;
        }
        board=start;
    }
    const std::string& path()const{return answer;}
    uint64_t expanded()const{return nodes;}
    uint64_t hits()const{return prunes;}
    uint64_t records()const{return used;}
    uint64_t evaluations()const{return evaluations_;}
    uint64_t lookups()const{return lookups_;}
};
}

