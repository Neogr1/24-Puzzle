#pragma once
#include "incremental.hpp"
#include <chrono>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>

namespace p24 {
// Search workspace survives weight changes. Immutable records preserve paths
// even when a better g-value supersedes an ancestor. Reopen improved states.
class AnytimeWorkspace {
    static constexpr uint32_t NONE = UINT32_MAX;
    struct Record { Key key; uint32_t parent, g; uint16_t h; uint8_t move; bool open; };
    struct Entry {
        double f; uint16_t h; uint32_t id;
        bool operator<(const Entry& b) const {
            return f != b.f ? f > b.f : h != b.h ? h > b.h : id < b.id;
        }
    };
    using Queue = std::priority_queue<Entry>;
    const Board& start;
    const Heuristic& heuristic;
    size_t cap;
    bool incremental;
    bool compact;
    unsigned move_offset;
    std::vector<uint32_t> slots;
    IncrementalHeuristic evaluator;
    std::vector<Record> records;
    std::unordered_map<Key,uint32_t,Hash> best_g;
    Queue weighted_open, admissible_open;
    double weight = 1;
    size_t slot(Key key) const {
        size_t i=Hash{}(key)&(slots.size()-1);
        while(slots[i]!=NONE && !(records[slots[i]].key==key))i=(i+1)&(slots.size()-1);
        return i;
    }
    uint32_t lookup(Key key) const {
        if(compact)return slots[slot(key)];
        auto it=best_g.find(key);return it==best_g.end()?NONE:it->second;
    }
    bool live(uint32_t id) const {
        const auto& r = records[id];
        if (!r.open) return false;
        return compact || lookup(r.key)==id;
    }
    void add(Key key,uint32_t parent,uint32_t g,int h,uint8_t move) {
        uint32_t id=static_cast<uint32_t>(records.size());
        records.push_back({key,parent,g,static_cast<uint16_t>(h),move,true});
        if(compact){size_t i=slot(key);if(slots[i]!=NONE)records[slots[i]].open=false;slots[i]=id;}
        else best_g[key]=id;
        weighted_open.push({g+weight*h,static_cast<uint16_t>(h),id});
        admissible_open.push({double(g+h),static_cast<uint16_t>(h),id});
    }
    void clean(Queue& q) { while (!q.empty() && !live(q.top().id)) q.pop(); }
    std::string path(uint32_t id) const {
        std::string p;
        for (;records[id].parent!=NONE;id=records[id].parent) p+=LABEL[records[id].move];
        std::reverse(p.begin(),p.end());
        return p;
    }
public:
    enum class Stop { goal, deadline, capacity, exhausted };
    AnytimeWorkspace(const Board& b,const Heuristic& h,size_t limit,bool inc,bool compact_index=false,unsigned order=0):
        start(b),heuristic(h),cap(limit),incremental(inc),compact(compact_index),move_offset(order%4),evaluator(h) {
        records.reserve(std::min<size_t>(cap,1000000));
        if(compact){size_t n=1;while(n<cap+cap/2+1)n*=2;slots.assign(n,NONE);}
        else best_g.reserve(std::min<size_t>(cap,1000000));
        add(pack(start),NONE,0,h(start),255);
    }
    void reweight(double w) {
        if(w==weight)return;
        weight=w;
        std::vector<Entry> entries; entries.reserve(compact?records.size():best_g.size());
        for(uint32_t id=0;id<records.size();++id) if(live(id)) {
            const auto& r=records[id]; entries.push_back({r.g+w*r.h,r.h,id});
        }
        weighted_open=Queue(std::less<Entry>(),std::move(entries));
    }
    int lower(int incumbent) {
        clean(admissible_open);
        return admissible_open.empty()?incumbent:std::min(incumbent,int(admissible_open.top().f));
    }
    template<class Result,class TimePoint>
    Stop advance(TimePoint deadline,Result& result) {
        uint64_t iterations=0;
        while(true){
            if((iterations++&255)==0 && std::chrono::steady_clock::now()>=deadline)return Stop::deadline;
            int upper=result.found?int(result.path.size()):std::numeric_limits<int>::max();
            if(lower(upper)>=upper && result.found)return Stop::exhausted;
            clean(weighted_open);
            if(weighted_open.empty())return Stop::exhausted;
            uint32_t id=weighted_open.top().id;
            Record r=records[id];
            if(r.g+r.h>=static_cast<uint32_t>(upper)){weighted_open.pop();records[id].open=false;continue;}
            Board b=unpack(r.key);
            if(r.h==0 && b==goal()){
                weighted_open.pop();records[id].open=false;
                auto p=path(id);if(!replay(start,p))throw std::logic_error("invalid anytime path");
                if(!result.found||p.size()<result.path.size()){result.path=std::move(p);result.found=true;return Stop::goal;}
                continue;
            }
            // Do not discard a frontier record if the complete expansion does not fit.
            if(records.size()+4>cap)return Stop::capacity;
            weighted_open.pop();records[id].open=false;
            ++result.expanded;
            int z=blank(b);if(incremental)evaluator.reset(b);
            for(int i=0;i<4;++i){
                int m=(i+move_offset)%4;
                if(r.move!=255 && m==(r.move^1))continue;
                int p=neighbor(z,m);if(p<0)continue;
                int tile=b[p];std::swap(b[z],b[p]);Key k=pack(b);uint32_t g=r.g+1;
                uint32_t old=lookup(k);
                if(old==NONE||records[old].g>g){
                    int h=incremental?evaluator.after(b,tile,p,z):heuristic(b);
                    if(g+h<static_cast<uint32_t>(upper))add(k,id,g,h,m);
                }
                std::swap(b[z],b[p]);
            }
            result.peak_nodes=std::max(result.peak_nodes,records.size());
        }
    }
};
}
