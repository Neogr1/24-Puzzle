#pragma once
#include "incremental.hpp"
#include "perimeter.hpp"
#include "grouped_open.hpp"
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
    struct Record { Key key; uint32_t parent, g; uint16_t h; uint8_t move; bool open; uint8_t blank_pos; };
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
    const Perimeter* perimeter;
    bool fast_state, bucket_lower, grouped_open;
    std::vector<uint32_t> f_counts;
    uint32_t min_f=UINT32_MAX;
    std::vector<uint32_t> slots;
    IncrementalHeuristic evaluator;
    std::vector<Record> records;
    std::unordered_map<Key,uint32_t,Hash> best_g;
    Queue weighted_open, admissible_open;
    GroupedOpen grouped;
    double weight = 1;
    int potential_target=-1;
    // Minimize the inverse of estimated potential, h/(B-g), for a strict
    // improvement target B. The independent admissible frontier is unchanged.
    double priority(uint32_t g,int h)const{
        if(potential_target<0)return g+weight*h;
        if(uint64_t(g)+h>uint64_t(potential_target))return std::numeric_limits<double>::infinity();
        if(h==0)return 0;
        return double(h)/double(potential_target-int(g));
    }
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
    void count_add(uint32_t f){
        if(f>=f_counts.size())f_counts.resize(size_t(f)+1,0);
        ++f_counts[f];min_f=std::min(min_f,f);
    }
    void close(uint32_t id){
        auto& r=records[id];if(!r.open)return;
        r.open=false;
        if(bucket_lower){
            uint32_t f=r.g+r.h;
            if(!f_counts[f])throw std::logic_error("lower bucket underflow");
            --f_counts[f];
            if(f==min_f&&!f_counts[f]){
                while(min_f<f_counts.size()&&!f_counts[min_f])++min_f;
                if(min_f==f_counts.size())min_f=UINT32_MAX;
            }
        }
    }
    void add(Key key,uint32_t parent,uint32_t g,int h,uint8_t move,uint8_t z) {
        uint32_t id=static_cast<uint32_t>(records.size());
        records.push_back({key,parent,g,static_cast<uint16_t>(h),move,true,z});
        if(compact){size_t i=slot(key);if(slots[i]!=NONE)close(slots[i]);slots[i]=id;}
        else{if(bucket_lower){auto old=lookup(key);if(old!=NONE)close(old);}best_g[key]=id;}
        if(grouped_open)grouped.push(id,g,static_cast<uint16_t>(h));
        else weighted_open.push({priority(g,h),static_cast<uint16_t>(h),id});
        if(bucket_lower)count_add(g+h);else admissible_open.push({double(g+h),static_cast<uint16_t>(h),id});
    }
    void clean(Queue& q) { while (!q.empty() && !live(q.top().id)) q.pop(); }
    bool open_empty()const{return grouped_open?grouped.empty():weighted_open.empty();}
    uint32_t open_top()const{return grouped_open?grouped.top():weighted_open.top().id;}
    void open_pop(){if(grouped_open)grouped.pop();else weighted_open.pop();}
    void clean_weighted(){while(!open_empty()&&!live(open_top()))open_pop();}
    std::string path(uint32_t id) const {
        std::string p;
        for (;records[id].parent!=NONE;id=records[id].parent) p+=LABEL[records[id].move];
        std::reverse(p.begin(),p.end());
        return p;
    }
public:
    enum class Stop { goal, deadline, capacity, exhausted };
    AnytimeWorkspace(const Board& b,const Heuristic& h,size_t limit,bool inc,bool compact_index=false,unsigned order=0,const Perimeter* tail=nullptr,bool fast=false,bool buckets=false,bool group_open=false):
        start(b),heuristic(h),cap(limit),incremental(inc),compact(compact_index),move_offset(order%4),perimeter(tail),fast_state(fast),bucket_lower(buckets),grouped_open(group_open),evaluator(h) {
        records.reserve(std::min<size_t>(cap,1000000));
        if(compact){size_t n=1;while(n<cap+cap/2+1)n*=2;slots.assign(n,NONE);}
        else best_g.reserve(std::min<size_t>(cap,1000000));
        add(pack(start),NONE,0,h(start),255,uint8_t(blank(start)));
    }
    void reweight(double w,int target=-1) {
        if(target==potential_target&&(target>=0||w==weight)){weight=w;return;}
        if(grouped_open&&target>=0)throw std::invalid_argument("grouped OPEN requires weighted priority");
        weight=w;potential_target=target;
        if(grouped_open){grouped.reweight(w);return;}
        std::vector<Entry> entries; entries.reserve(compact?records.size():best_g.size());
        for(uint32_t id=0;id<records.size();++id) if(live(id)) {
            const auto& r=records[id]; entries.push_back({priority(r.g,r.h),r.h,id});
        }
        weighted_open=Queue(std::less<Entry>(),std::move(entries));
    }
    int lower(int incumbent) {
        if(bucket_lower)return min_f==UINT32_MAX?incumbent:std::min(incumbent,int(min_f));
        clean(admissible_open);
        return admissible_open.empty()?incumbent:std::min(incumbent,int(admissible_open.top().f));
    }
    // Reuse already-discovered prefixes to checkpoints on the incumbent.
    // A checkpoint may be CLOSED; its immutable parent chain is still valid.
    template<class Result>
    bool stitch(Result& result) const {
        if(!result.found||result.path.empty())return false;
        const std::string original=result.path;
        Board b=start;int z=blank(b);uint32_t best_id=NONE;size_t best_cut=0,best=original.size();
        for(size_t i=0;i<=original.size();++i){
            auto id=lookup(pack(b));
            if(id!=NONE&&size_t(records[id].g)+original.size()-i<best){
                best=size_t(records[id].g)+original.size()-i;best_id=id;best_cut=i;
            }
            if(i==original.size())break;
            int m=int(std::find(LABEL,LABEL+4,original[i])-LABEL);int p=m<4?neighbor(z,m):-1;
            if(p<0)throw std::logic_error("invalid incumbent checkpoint");
            std::swap(b[z],b[p]);z=p;
        }
        if(best_id==NONE)return false;
        auto candidate=path(best_id)+original.substr(best_cut);
        if(candidate.size()!=best||!replay(start,candidate))throw std::logic_error("invalid stitched solution");
        result.path=std::move(candidate);return true;
    }
    template<class Result,class TimePoint>
    Stop advance(TimePoint deadline,Result& result) {
        uint64_t iterations=0;
        while(true){
            if((iterations++&255)==0 && std::chrono::steady_clock::now()>=deadline)return Stop::deadline;
            int upper=result.found?int(result.path.size()):std::numeric_limits<int>::max();
            if(lower(upper)>=upper && result.found)return Stop::exhausted;
            clean_weighted();
            if(open_empty())return Stop::exhausted;
            uint32_t id=open_top();
            Record r=records[id];
            if(r.g+r.h>=static_cast<uint32_t>(upper)){open_pop();close(id);continue;}
            // An exact suffix closes this record safely: every continuation
            // through it is at least as long as g + exact distance.
            // A later lower-g arrival still reopens the state.
            if(perimeter&&r.h<=perimeter->depth()){
                int d=perimeter->distance(r.key);
                if(d>=0){
                    open_pop();close(id);
                    if(size_t(r.g)+d<static_cast<size_t>(upper)){
                        auto p=path(id)+perimeter->suffix(r.key);
                        if(p.size()!=size_t(r.g)+d||!replay(start,p))throw std::logic_error("invalid perimeter solution");
                        result.path=std::move(p);result.found=true;return Stop::goal;
                    }
                    continue;
                }
            }
            Board b=unpack(r.key);
            if(r.h==0 && b==goal()){
                open_pop();close(id);
                auto p=path(id);if(!replay(start,p))throw std::logic_error("invalid anytime path");
                if(!result.found||p.size()<result.path.size()){result.path=std::move(p);result.found=true;return Stop::goal;}
                continue;
            }
            // Do not discard a frontier record if the complete expansion does not fit.
            if(records.size()+4>cap)return Stop::capacity;
            open_pop();close(id);
            ++result.expanded;
            if(progress_enabled&&(result.expanded&32767)==0)search_progress(result.expanded,result.lower,result.found?int(result.path.size()):-1,result.peak_nodes);
            int z=fast_state?r.blank_pos:blank(b);bool reset_done=false;if(incremental&&!fast_state){evaluator.reset(b);reset_done=true;}
            for(int i=0;i<4;++i){
                int m=(i+move_offset)%4;
                if(r.move!=255 && m==(r.move^1))continue;
                int p=neighbor(z,m);if(p<0)continue;
                int tile=b[p];std::swap(b[z],b[p]);Key k=fast_state?moved_key(r.key,z,p,tile):pack(b);uint32_t g=r.g+1;
                uint32_t old=lookup(k);
                if(old==NONE||records[old].g>g){
                    int h;
                    if(fast_state&&old!=NONE)h=records[old].h;
                    else{
                        if(incremental&&!reset_done){std::swap(b[z],b[p]);evaluator.reset(b);std::swap(b[z],b[p]);reset_done=true;}
                        h=incremental?evaluator.after(b,tile,p,z):heuristic(b);
                    }
                    if(g+h<static_cast<uint32_t>(upper))add(k,id,g,h,m,uint8_t(p));
                }
                std::swap(b[z],b[p]);
            }
            result.peak_nodes=std::max(result.peak_nodes,records.size());
        }
    }
};
}
