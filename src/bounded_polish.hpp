#pragma once
#include "incremental.hpp"
#include <chrono>
#include <unordered_map>

namespace p24 {
// A bounded DFS that caches only completely exhausted subproblems.
// Cache entries include the incoming move: excluding its inverse is the
// only path-dependent pruning rule. No hash-only or partial-search pruning.
class BoundedPolisher {
public:
    using Clock=std::chrono::steady_clock;
    enum class Status {found,exhausted,deadline};
private:
    struct Entry {
        Key key{};
        int remaining=-1;
        int prev=-2;
    };
    const Board start;
    Board board;
    const Heuristic& heuristic;
    IncrementalHeuristic evaluator;
    std::vector<Entry> tt;
    std::string current,answer;
    Clock::time_point deadline;
    uint64_t visits=0;
    uint64_t expansions=0,cache_hits=0,heuristic_evals=0;
    size_t used=0;
    struct Child {int move,pos,tile,h;Key key;};
    Status dfs(Key key,int z,int prev,int g,int h,int bound){
        if((visits++&255)==0&&Clock::now()>=deadline)return Status::deadline;
        if(g+h>bound)return Status::exhausted;
        if(h==0&&board==goal()){answer=current;return Status::found;}
        int remaining=bound-g;
        size_t idx=(Hash{}(key)^ (size_t(prev+1)*size_t(0x9e3779b9u)))&(tt.size()-1);
        auto& e=tt[idx];
        if(e.remaining>=remaining&&e.prev==prev&&e.key==key){++cache_hits;return Status::exhausted;}
        ++expansions;
        std::array<Child,4> children{};int count=0;
        for(int m=0;m<4;++m){
            if(prev>=0&&m==(prev^1))continue;
            int p=neighbor(z,m);if(p<0)continue;
            int tile=board[p];std::swap(board[z],board[p]);
            ++heuristic_evals;int hv=evaluator.after(board,tile,p,z);
            std::swap(board[z],board[p]);
            if(g+1+hv<=bound)children[count++]={m,p,tile,hv,moved_key(key,z,p,tile)};
        }
        // Insertion sort over at most four children; stable tie ordering.
        for(int i=1;i<count;++i){Child c=children[i];int j=i;
            while(j>0&&children[j-1].h>c.h){children[j]=children[j-1];--j;}
            children[j]=c;
        }
        for(int i=0;i<count;++i){
            const auto c=children[i];
            std::swap(board[z],board[c.pos]);evaluator.move(board,c.tile,c.pos,z);
            current+=LABEL[c.move];
            auto status=dfs(c.key,c.pos,c.move,g+1,c.h,bound);
            current.pop_back();
            std::swap(board[z],board[c.pos]);evaluator.move(board,c.tile,z,c.pos);
            if(status!=Status::exhausted)return status;
        }
        // A collision evicts old knowledge only. Never records partial work.
        if(e.remaining<0)++used;
        if(e.prev!=prev||!(e.key==key)||e.remaining<remaining)e={key,remaining,prev};
        return Status::exhausted;
    }
public:
    BoundedPolisher(const Board& b,const Heuristic& h,size_t cap,size_t max_slots=(1u<<20)):start(b),board(b),heuristic(h),evaluator(h){
        if(!max_slots||(max_slots&(max_slots-1)))throw std::invalid_argument("bounded table slots must be a power of two");
        size_t slots=1;while(slots<=cap/2&&slots<max_slots)slots*=2;
        tt.resize(slots);evaluator.reset(board);
    }
    Status run(int bound,Clock::time_point end){
        deadline=end;current.clear();answer.clear();visits=0;
        auto status=dfs(pack(start),blank(start),-1,0,evaluator.value(),bound);
        if(board!=start||evaluator.value()!=heuristic(start))throw std::logic_error("polish undo mismatch");
        if(status==Status::found&&(int(answer.size())>bound||!replay(start,answer)))throw std::logic_error("polish invalid path");
        return status;
    }
    const std::string& path()const{return answer;}
    uint64_t expanded()const{return expansions;}
    uint64_t hits()const{return cache_hits;}
    uint64_t evaluations()const{return heuristic_evals;}
    size_t records()const{return used;}
};
inline void test_bounded_polisher(){
    Heuristic h;h.fast_lines=true;
    // Independent exact BFS to depth 9; sample states from every layer.
    std::unordered_map<Key,int,Hash> seen;
    std::vector<Key> layer{pack(goal())};seen.emplace(layer[0],0);
    size_t checked=0;
    for(int d=0;d<=9;++d){
        std::vector<Key> next;
        for(size_t i=0;i<layer.size();++i){
            Board b=unpack(layer[i]);int z=blank(b);
            if(i<8){
                // Deliberately force collisions in a four-entry TT.
                BoundedPolisher p(b,h,4);auto end=BoundedPolisher::Clock::now()+std::chrono::seconds(2);
                if(d>=2&&p.run(d-2,end)!=BoundedPolisher::Status::exhausted)throw std::logic_error("polish false shorter path");
                if(p.run(d,end)!=BoundedPolisher::Status::found||p.path().size()!=size_t(d))throw std::logic_error("polish BFS mismatch");
                ++checked;
            }
            if(d<9)for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;auto k=moved_key(layer[i],z,q,b[q]);if(seen.emplace(k,d+1).second)next.push_back(k);}
        }
        layer.swap(next);
    }
    Board one=goal();std::swap(one[23],one[24]);BoundedPolisher p(one,h,8);
    if(p.run(3,BoundedPolisher::Clock::now()-std::chrono::seconds(1))!=BoundedPolisher::Status::deadline||
       p.run(1,BoundedPolisher::Clock::now()+std::chrono::seconds(1))!=BoundedPolisher::Status::found||p.path()!="R")
        throw std::logic_error("polish deadline recovery");
    std::cout<<"PASS bounded DFS exact distances, collision and timeout checks: "<<checked<<'\n';
}
}

