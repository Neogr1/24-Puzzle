#pragma once
#include "incremental.hpp"
#include <chrono>
#include <array>
#include <limits>
#include <string>
#include <vector>

namespace p24 {
// Exact-key, per-outgoing-edge certificates for a bounded non-backtracking DFS.
// fail[m] encodes one plus the maximum remaining budget for which moving m
// has been proved impossible without an immediate inverse. It applies to any
// incoming move provided m is legal and is not excluded by that incoming move.
// A failed heuristic bound and a fully exhausted child are valid certificates;
// a found path or interrupted child is never a certificate.
class EdgeExhaustionDFS {
public:
    using Clock=std::chrono::steady_clock;
    enum class Status {found, exhausted, deadline};
private:
    struct Entry { Key key{}; std::array<uint16_t,4> fail{}; };
    const Board start;
    Board board;
    const Heuristic& heuristic;
    IncrementalHeuristic evaluator;
    std::vector<Entry> tt;
    std::string current,answer;
    Clock::time_point deadline;
    uint64_t visits=0,expansions=0,edge_hits=0,cache_writes=0,full_hits=0,collisions=0,heuristic_evals=0;
    size_t used=0;
    struct Child { int move,pos,tile,h; Key key; };
    static uint16_t encode(int remaining) {
        return uint16_t(std::min(remaining+1,int(std::numeric_limits<uint16_t>::max())));
    }
    void commit(size_t idx,Key key,const std::array<uint16_t,4>& fail){
        if(!std::any_of(fail.begin(),fail.end(),[](uint16_t x){return x!=0;}))return;
        auto& e=tt[idx];
        if(e.key==key){for(int m=0;m<4;++m)e.fail[m]=std::max(e.fail[m],fail[m]);}
        else{
            if(std::any_of(e.fail.begin(),e.fail.end(),[](uint16_t x){return x!=0;}))++collisions;
            else ++used;
            e={key,fail};
        }
        ++cache_writes;
    }
    Status dfs(Key key,int z,int prev,int g,int h,int bound){
        if((visits++&255)==0&&Clock::now()>=deadline)return Status::deadline;
        if(g+h>bound)return Status::exhausted;
        if(h==0&&board==goal()){answer=current;return Status::found;}
        const int remaining=bound-g;
        const uint16_t req=encode(remaining);
        const size_t idx=Hash{}(key)&(tt.size()-1);
        const auto& e=tt[idx];
        auto fail=e.key==key?e.fail:std::array<uint16_t,4>{};
        // Snapshot the entry because recursive calls may replace its slot.
        std::array<Child,4> children{};int count=0;bool evaluated=false;
        for(int m=0;m<4;++m){
            if(prev>=0&&m==(prev^1))continue;
            int p=neighbor(z,m);if(p<0)continue;
            if(fail[m]>=req){++edge_hits;continue;}
            evaluated=true;
            int tile=board[p];std::swap(board[z],board[p]);
            ++heuristic_evals;int hv=evaluator.after(board,tile,p,z);
            std::swap(board[z],board[p]);
            if(g+1+hv<=bound)children[count++]={m,p,tile,hv,moved_key(key,z,p,tile)};
            else fail[m]=std::max(fail[m],encode(hv)); // remaining <= hv fails
        }
        if(!evaluated){++full_hits;return Status::exhausted;}
        ++expansions;
        for(int i=1;i<count;++i){Child c=children[i];int j=i;
            while(j>0&&children[j-1].h>c.h){children[j]=children[j-1];--j;}
            children[j]=c;
        }
        for(int i=0;i<count;++i){
            const auto c=children[i];
            std::swap(board[z],board[c.pos]);evaluator.move(board,c.tile,c.pos,z);
            current+=LABEL[c.move];
            auto status=dfs(c.key,c.pos,c.move,g+1,c.h,bound);
            current.pop_back();std::swap(board[z],board[c.pos]);evaluator.move(board,c.tile,z,c.pos);
            if(status!=Status::exhausted){
                // Preserve only siblings that have really finished, even on deadline/found.
                commit(idx,key,fail);return status;
            }
            fail[c.move]=std::max(fail[c.move],req);
        }
        commit(idx,key,fail);return Status::exhausted;
    }
public:
    EdgeExhaustionDFS(const Board& b,const Heuristic& h,size_t slots):start(b),board(b),heuristic(h),evaluator(h){
        if(!slots||(slots&(slots-1)))throw std::invalid_argument("edge table slots must be a power of two");
        tt.resize(slots);evaluator.reset(board);
    }
    Status run(int bound,Clock::time_point end){
        if(bound<0||bound>=int(std::numeric_limits<uint16_t>::max())-1)throw std::invalid_argument("edge bound out of range");
        deadline=end;current.clear();answer.clear();visits=0;
        auto status=dfs(pack(start),blank(start),-1,0,evaluator.value(),bound);
        if(board!=start||evaluator.value()!=heuristic(start))throw std::logic_error("edge undo mismatch");
        if(status==Status::found&&(int(answer.size())>bound||!replay(start,answer)))throw std::logic_error("edge invalid path");
        return status;
    }
    const std::string& path()const{return answer;}
    uint64_t expanded()const{return expansions;}
    uint64_t hits()const{return edge_hits;}
    uint64_t evaluations()const{return heuristic_evals;}
    uint64_t full_cache_hits()const{return full_hits;}
    uint64_t writes()const{return cache_writes;}
    uint64_t replacements()const{return collisions;}
    size_t records()const{return used;}
};

inline void test_edge_exhaustion(){
    Heuristic h;h.fast_lines=true;
    std::unordered_map<Key,int,Hash> seen;
    std::vector<Key> layer{pack(goal())};seen.emplace(layer[0],0);size_t checked=0;
    using D=EdgeExhaustionDFS;
    for(int d=0;d<=10;++d){
        std::vector<Key> next;
        for(size_t i=0;i<layer.size();++i){
            Board b=unpack(layer[i]);int z=blank(b);
            if(i<12){
                for(size_t cap:{size_t(1),size_t(4),size_t(1024)}){
                    D p(b,h,cap);auto end=D::Clock::now()+std::chrono::seconds(2);
                    if(d>=2&&p.run(d-2,end)!=D::Status::exhausted)throw std::logic_error("edge false shorter path");
                    if(p.run(d,end)!=D::Status::found||p.path().size()!=size_t(d))throw std::logic_error("edge BFS mismatch");
                    if(d>=2&&p.run(d-2,end)!=D::Status::exhausted)throw std::logic_error("edge invalid reuse");
                    if(p.run(d,end)!=D::Status::found||p.path().size()!=size_t(d))throw std::logic_error("edge invalid after found");
                    ++checked;
                }
            }
            if(d<10)for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;auto k=moved_key(layer[i],z,q,b[q]);if(seen.emplace(k,d+1).second)next.push_back(k);}
        }
        layer.swap(next);
    }
    Board one=goal();std::swap(one[23],one[24]);D p(one,h,4);
    if(p.run(3,D::Clock::now()-std::chrono::seconds(1))!=D::Status::deadline||
       p.run(1,D::Clock::now()+std::chrono::seconds(1))!=D::Status::found||p.path()!="R")
        throw std::logic_error("edge deadline recovery");
    std::cout<<"PASS edge certificates exact BFS, collisions, reuse, deadlines: "<<checked<<'\n';
}
}
