#pragma once
#include "incremental.hpp"
#include "ranked_beam_node.hpp"
#include "branch_stats.hpp"
#include "search_record.hpp"
#include "dense_index.hpp"
#include "rank_keep.hpp"
#include "retired_g.hpp"
#include <type_traits>
#include "perimeter.hpp"
#include "grouped_open.hpp"
#include "residual_order.hpp"
#include "restart_bound.hpp"
#include "threshold_lookahead.hpp"
#include "reverse_frontier.hpp"
#include "root_pattern_tracker.hpp"
#include <chrono>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>

namespace p24 {
// Search workspace survives weight changes. Immutable records preserve paths
// even when a better g-value supersedes an ancestor. Reopen improved states.
template<bool PackedRecords=false,bool WideRecords=false> class AnytimeWorkspaceImpl {
    static constexpr uint32_t NONE = UINT32_MAX;
    static_assert(!WideRecords||PackedRecords);
    using PackedRecord=PackedSearchRecord<Key,WideRecords?26:25>;
    using PackedIndex=DenseIndex<WideRecords?26:25>;
    using Record=std::conditional_t<PackedRecords,PackedRecord,FullSearchRecord<Key>>;
    static_assert(sizeof(Record)==(PackedRecords?24:32));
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
    const ReverseFrontier* reverse_frontier;
    const RootPatternTracker* tracker;
    bool fast_state, bucket_lower, grouped_open, fingerprint_index;
    unsigned packed_index=0;
    static constexpr uint32_t ID_MASK=(1u<<23)-1;
    std::vector<uint32_t> f_counts;
    uint32_t min_f=UINT32_MAX;
    std::vector<uint32_t> slots;
    IncrementalHeuristic evaluator;
    std::vector<Record> records;
    RetiredG<Key,Hash> retired;
    bool retired_active=false;
    uint64_t retired_writes=0,retired_replacements=0;
    // Opt-in: one byte per record, only allocated for deferred dual evaluation.
    int dual_lazy_window=-1;
    unsigned rank_stride=0,rank_model=0;uint64_t rank_ticks=0;
    RestartBoundCache<Key,Hash>* bound_cache=nullptr;
    unsigned bound_window=0,look_depth=0;uint64_t look_ticks=0;
    std::vector<uint8_t> dual_checked;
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
    uint32_t tag(size_t hash)const{return uint32_t(hash>>(sizeof(size_t)*8-9))<<23;}
    uint32_t decode(uint32_t slot_value)const{if constexpr(PackedRecords){if(packed_index)return PackedIndex::decode(slot_value);}return fingerprint_index&&slot_value!=NONE?slot_value&ID_MASK:slot_value;}
    uint32_t encode(uint32_t id,size_t hash)const{if constexpr(PackedRecords){if(packed_index)return PackedIndex::encode(id,hash);}return fingerprint_index?id|tag(hash):id;}
    size_t slot(Key key,size_t hash) const {
        if constexpr(PackedRecords){if(packed_index){
            size_t i=packed_index==2?PackedIndex::home(hash,slots.size()):hash&(slots.size()-1);
            while(slots[i]!=NONE){
                uint32_t v=slots[i];
                if(PackedIndex::match(v,hash)&&records[PackedIndex::decode(v)].key()==key)break;
                i=packed_index==2?PackedIndex::next(i,slots.size()):(i+1)&(slots.size()-1);
            }return i;
        }}
        size_t i=hash&(slots.size()-1);
        const uint32_t wanted=tag(hash);
        while(slots[i]!=NONE){
            const uint32_t value=slots[i];
            if((!fingerprint_index||(value&~ID_MASK)==wanted)&&records[decode(value)].key()==key)break;
            i=(i+1)&(slots.size()-1);
        }
        return i;
    }
    uint32_t lookup(Key key) const {
        if(compact)return decode(slots[slot(key,Hash{}(key))]);
        auto it=best_g.find(key);return it==best_g.end()?NONE:it->second;
    }
    bool live(uint32_t id) const {
        const auto& r = records[id];
        if (!r.open()) return false;
        return compact || lookup(r.key())==id;
    }
    void count_add(uint32_t f){
        if(f>=f_counts.size())f_counts.resize(size_t(f)+1,0);
        ++f_counts[f];min_f=std::min(min_f,f);
    }
    void close(uint32_t id){
        auto& r=records[id];if(!r.open())return;
        r.set_open(false);
        if(bucket_lower){
            uint32_t f=r.g()+r.h();
            if(!f_counts[f])throw std::logic_error("lower bucket underflow");
            --f_counts[f];
            if(f==min_f&&!f_counts[f]){
                while(min_f<f_counts.size()&&!f_counts[min_f])++min_f;
                if(min_f==f_counts.size())min_f=UINT32_MAX;
            }
        }
    }
    void add(Key key,uint32_t parent,uint32_t g,int h,uint8_t move,uint8_t z,RootPatternTracker::Packed tracked={},bool checked=false) {
        uint32_t id=static_cast<uint32_t>(records.size());
        if constexpr(PackedRecords){if(h<0||h>int(PackedRecord::H_MASK)||g>id||g>PackedRecord::G_MASK)throw std::logic_error("packed record invariant");}
        records.emplace_back(key,parent,g,static_cast<uint16_t>(h),move,true,z,tracked);
        if(dual_lazy_window>=0)dual_checked.push_back(checked);
        if(compact){size_t hash=Hash{}(key),i=slot(key,hash);if(slots[i]!=NONE)close(decode(slots[i]));slots[i]=encode(id,hash);}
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
        for (;records[id].parent()!=NONE;id=records[id].parent()) p+=LABEL[records[id].move()];
        std::reverse(p.begin(),p.end());
        return p;
    }
public:
    enum class Stop { goal, deadline, capacity, exhausted };
    AnytimeWorkspaceImpl(const Board& b,const Heuristic& h,size_t limit,bool inc,bool compact_index=false,unsigned order=0,const Perimeter* tail=nullptr,bool fast=false,bool buckets=false,bool group_open=false,bool fingerprint=false,const ReverseFrontier* reverse=nullptr,const RootPatternTracker* root_tracker=nullptr,int lazy_window=-1,unsigned ranking_stride=0,RestartBoundCache<Key,Hash>* shared_bounds=nullptr,unsigned window=0,unsigned threshold_depth=0,bool reserve_records=false,unsigned packed_index_mode=0,unsigned ranking_model=0,unsigned retired_bits=0):
        start(b),heuristic(h),cap(limit),incremental(inc),compact(compact_index),move_offset(order%4),perimeter(tail),reverse_frontier(reverse),tracker(root_tracker),fast_state(fast),bucket_lower(buckets),grouped_open(group_open),fingerprint_index(fingerprint),packed_index(packed_index_mode),evaluator(h),retired(retired_bits),dual_lazy_window(lazy_window),rank_stride(ranking_stride),rank_model(ranking_model),bound_cache(shared_bounds),bound_window(window),look_depth(threshold_depth) {
        if(retired_bits&&(!PackedRecords||!compact||!fast_state||!bucket_lower||!grouped_open||tracker||reverse||tail||lazy_window>=0||ranking_stride||shared_bounds))throw std::invalid_argument("retired cache requires plain packed forward workspace");
        if(packed_index&&(!PackedRecords||packed_index>2||!compact||fingerprint_index||cap>PackedIndex::max_cap||sizeof(size_t)<8))throw std::invalid_argument("packed index requires 64-bit packed compact records within capacity");
        if constexpr(PackedRecords){if(cap>PackedIndex::max_cap||(WideRecords&&packed_index!=2)||tracker||dual_lazy_window>=0||!compact||!fast_state||!bucket_lower||!grouped_open||fingerprint_index)throw std::invalid_argument("packed records require standard compact grouped forward workspace");}
        if(bound_cache&&((!window&&!look_depth)||!compact||!fast_state||!bucket_lower||!grouped_open||tracker||reverse||tail||lazy_window>=0||ranking_stride))throw std::invalid_argument("invalid restart-bound workspace");
        if(look_depth&&(!bound_cache||window||(look_depth!=2&&look_depth!=4)))throw std::invalid_argument("invalid threshold lookahead workspace");
        if(rank_model&&(!PackedRecords||!rank_stride||rank_model>2||h.line_fusion||h.pdbs.size()!=1||!h.pdbs[0].packed_mode))throw std::invalid_argument("hard ranking requires packed regular 6666 workspace");
        if(rank_stride&&(!grouped_open||!bucket_lower||!compact||!fast_state||tracker||reverse_frontier||perimeter||lazy_window>=0||h.pdbs.size()!=1||!h.symmetry||!h.pdbs[0].zero_mode||h.dual_mixed||h.dynamic_partitions||h.pdbs[0].groups!=partition("6666")))throw std::invalid_argument("invalid residual ranking workspace");
        if(dual_lazy_window>=0&&(!compact||!bucket_lower||!grouped_open||!fast_state||tracker||h.dual_mixed||h.dual_partitions.size()!=1))throw std::invalid_argument("invalid lazy dual workspace configuration");
        if(dual_lazy_window>=0)dual_checked.reserve(std::min<size_t>(cap,1000000));
        if(fingerprint_index&&(!compact||cap>ID_MASK))throw std::invalid_argument("fingerprint index requires compact index and <=8388607 records");
        // Reserve the exact cap only when requested. This avoids transient
        // coexistence of old and doubled record arrays at large capacities.
        records.reserve(reserve_records?cap:std::min<size_t>(cap,1000000));
        if(compact){size_t n=1;if(packed_index==2)n=PackedIndex::slots(cap);else while(n<cap+cap/2+1)n*=2;slots.assign(n,NONE);}
        else best_g.reserve(std::min<size_t>(cap,1000000));
        RootPatternTracker::Packed tracked=tracker?tracker->root():RootPatternTracker::Packed{};
        add(pack(start),NONE,0,std::max(h(start),RootPatternTracker::sum(tracked)),255,uint8_t(blank(start)),tracked);
    }
    // Import legal prefix witnesses as ordinary OPEN nodes. Root remains
    // OPEN; never mark a prefix expanded without expanding its successors.
    // A better known g supersedes the incoming witness in the usual way.
    template<class TimePoint>
    size_t import_prefixes(const std::vector<std::string>& prefixes,int upper,TimePoint deadline){
        if(!PackedRecords||!compact||!bucket_lower||!grouped_open||tracker||dual_lazy_window>=0)
            throw std::logic_error("prefix import requires plain packed workspace");
        size_t added=0;
        for(const auto& prefix:prefixes){
            if(std::chrono::steady_clock::now()>=deadline||records.size()+4>=cap)break;
            Board b=start;int z=blank(b);uint32_t parent=lookup(pack(b));
            if(parent==NONE)throw std::logic_error("prefix import missing root");
            for(char ch:prefix){
                if(std::chrono::steady_clock::now()>=deadline||records.size()+4>=cap)break;
                int m=int(std::find(LABEL,LABEL+4,ch)-LABEL);
                int q=m<4?neighbor(z,m):-1;
                if(q<0)throw std::invalid_argument("illegal imported prefix");
                std::swap(b[z],b[q]);z=q;
                Key key=pack(b);
                unsigned g=records[parent].g()+1;
                auto old=lookup(key);
                if(old!=NONE&&records[old].g()<=g){parent=old;continue;}
                int hv=heuristic(b);
                if(uint64_t(g)+hv>=uint64_t(upper))break;
                add(key,parent,g,hv,uint8_t(m),uint8_t(z));
                parent=uint32_t(records.size()-1);++added;
            }
        }
        return added;
    }
    // Import a parent-ordered retained beam tree, re-evaluating h and
    // verifying each imported edge. Keep ordinary root coverage.
    // A record may be closed ONLY when every legal successor already has
    // a witness with g <= parent.g+1; all other records remain OPEN.
    template<class TimePoint>
    std::pair<size_t,size_t> import_tree(const std::vector<RankedBeamNode>& tree,int upper,TimePoint deadline,bool cover){
        if(!PackedRecords||!compact||!bucket_lower||!grouped_open||tracker||dual_lazy_window>=0||records.size()!=1)
            throw std::logic_error("tree import requires fresh packed workspace");
        if(tree.empty())return {};
        if(tree.front().key!=pack(start)||tree.front().parent!=NONE||tree.front().z()!=unsigned(blank(start)))
            throw std::logic_error("tree root");
        std::vector<uint32_t> map(tree.size(),NONE);map[0]=0;
        auto now=std::chrono::steady_clock::now();
        auto insertion_end=cover?now+(deadline-now)*3/4:deadline;
        size_t added=0,closed=0;
        for(size_t i=1;i<tree.size();++i){
            if((i&255)==0&&std::chrono::steady_clock::now()>=insertion_end)break;
            if(records.size()+4>=cap)break;
            const auto& n=tree[i];if(n.parent>=i||n.move()>=4)throw std::logic_error("tree parent");
            uint32_t parent=map[n.parent];if(parent==NONE)continue;
            const auto& r=records[parent];Board b=unpack(r.key());int z=blank(b),q=neighbor(z,n.move());
            if(q<0||unsigned(q)!=n.z())throw std::logic_error("tree move");
            std::swap(b[z],b[q]);
            if(pack(b)!=n.key)throw std::logic_error("tree edge");
            unsigned g=r.g()+1;auto old=lookup(n.key);
            if(old!=NONE&&records[old].g()<=g){map[i]=old;continue;}
            int hv=heuristic(b);
            if(uint64_t(g)+hv>=uint64_t(upper))continue;
            add(n.key,parent,g,hv,uint8_t(n.move()),uint8_t(q));
            map[i]=uint32_t(records.size()-1);++added;
        }
        if(cover)for(uint32_t id=1;id<records.size();++id){
            if((id&255)==0&&std::chrono::steady_clock::now()>=deadline)break;
            const auto& r=records[id];
            if(!r.open()||lookup(r.key())!=id||r.h()==0)continue;
            Board b=unpack(r.key());int z=blank(b);bool covered=true;
            for(int m=0;m<4;++m){
                int q=neighbor(z,m);if(q<0)continue;
                auto k=moved_key(r.key(),z,q,b[q]);auto child=lookup(k);
                if(child==NONE||records[child].g()>r.g()+1){covered=false;break;}
            }
            if(covered){close(id);++closed;}
        }
        return {added,closed};
    }
    // Keep every improving live frontier node and its immutable parent chain.
    // Forget only closed/stale nodes not needed by those chains. Forgetting a
    // duplicate-table entry can cause re-expansion, not loss of a solution.
    // Return reclaimed record count; zero means caller can fall back to restart.
    size_t reclaim(int upper){
        if(!compact||!bucket_lower||!grouped_open||potential_target>=0||dual_lazy_window>=0||rank_stride)
            throw std::logic_error("reclaim requires compact grouped weighted OPEN and lower buckets");
        const size_t old_size=records.size();
        constexpr uint32_t MARK=UINT32_MAX-1;
        std::vector<uint32_t> map(old_size,NONE);
        size_t kept=0;
        for(size_t i=old_size;i-->0;){
            const auto& r=records[i];
            if(map[i]!=MARK&&(!r.open()||uint64_t(r.g())+r.h()>=uint64_t(upper)))continue;
            map[i]=MARK;++kept;
            if(r.parent()!=NONE)map[r.parent()]=MARK;
        }
        if(old_size-kept<std::max<size_t>(1,old_size/5))return 0;
        uint32_t dest=0;
        for(size_t i=0;i<old_size;++i){
            if(map[i]!=MARK)continue;
            auto r=records[i];
            if(r.parent()!=NONE){
                if(map[r.parent()]>=dest)throw std::logic_error("broken reclaim parent");
                r.set_parent(map[r.parent()]);
            }
            r.set_open(r.open()&&uint64_t(r.g())+r.h()<uint64_t(upper));
            map[i]=dest;records[dest++]=r;
        }
        records.resize(dest);
        std::fill(slots.begin(),slots.end(),NONE);
        grouped=GroupedOpen{};grouped.reweight(weight);
        f_counts.clear();min_f=UINT32_MAX;
        for(uint32_t id=0;id<records.size();++id){
            const auto& r=records[id];
            size_t hash=Hash{}(r.key()),i=slot(r.key(),hash);
            uint32_t old=decode(slots[i]);
            if(old==NONE||records[old].g()>r.g())slots[i]=encode(id,hash);
        }
        for(uint32_t id=0;id<records.size();++id){
            const auto& r=records[id];if(!r.open())continue;
            if(lookup(r.key())!=id)throw std::logic_error("reclaim lost live best-g");
            grouped.push(id,r.g(),r.h());count_add(r.g()+r.h());
        }
        return old_size-kept;
    }
    // Packed-only capacity recovery: preserve the complete improving OPEN
    // and every predecessor. Rank of a marked old ID is its exact new ID.
    // The read-only marking phase can abort; once committing, finish atomically.
    template<class TimePoint>
    size_t reclaim_ranked(int upper,unsigned min_percent,TimePoint deadline,bool single_pass=false){
        if(!PackedRecords||!compact||!bucket_lower||!grouped_open||potential_target>=0||dual_lazy_window>=0||(rank_stride&&!rank_model)||tracker||min_percent<1||min_percent>99)
            throw std::logic_error("ranked reclaim requires standard packed workspace");
        const size_t old_size=records.size();
        RankKeep keep(old_size);
        for(size_t i=old_size;i-->0;){
            if((i&65535)==0&&std::chrono::steady_clock::now()>=deadline)return 0;
            const auto& r=records[i];
            if(r.open()&&uint64_t(r.g())+r.h()<uint64_t(upper))keep.mark(i);
            if(keep.has(i)&&r.parent()!=NONE)keep.mark(r.parent());
        }
        const size_t kept=keep.seal();
        if(old_size-kept<std::max<size_t>(1,old_size*min_percent/100)||std::chrono::steady_clock::now()>=deadline)return 0;
        // Free the old OPEN before rebuilding to avoid holding two queues.
        grouped=GroupedOpen{};grouped.reweight(weight);
        uint32_t dest=0;
        for(size_t i=0;i<old_size;++i){
            if(!keep.has(i)){
                if(retired.enabled()&&!records[i].open()){
                    unsigned changed=retired.remember(records[i].key(),records[i].g());
                    retired_writes+=changed!=0;retired_replacements+=changed==2;
                }
                continue;
            }
            auto r=records[i];
            if(r.parent()!=NONE){auto p=keep.rank(r.parent());if(p>=dest)throw std::logic_error("broken rank parent");r.set_parent(p);}
            r.set_open(r.open()&&uint64_t(r.g())+r.h()<uint64_t(upper));
            records[dest++]=r;
        }
        if(dest!=kept)throw std::logic_error("rank keep count");
        records.resize(dest);
        std::fill(slots.begin(),slots.end(),NONE);
        f_counts.clear();min_f=UINT32_MAX;
        for(uint32_t id=0;id<records.size();++id){
            const auto& r=records[id];
            size_t hash=Hash{}(r.key()),i=slot(r.key(),hash);
            uint32_t old=decode(slots[i]);
            if(old==NONE||records[old].g()>r.g()){
                // IDs are visited in order. A live compact record is the
                // unique best-g version; any later supersession is a bug.
                if(single_pass&&old!=NONE&&records[old].open())throw std::logic_error("rank reclaim superseded live record");
                slots[i]=encode(id,hash);
            }else if(single_pass&&r.open())throw std::logic_error("rank reclaim nonbest live record");
            if(single_pass&&r.open()){grouped.push(id,r.g(),r.h());count_add(r.g()+r.h());}
        }
        if(!single_pass)for(uint32_t id=0;id<records.size();++id){
            const auto& r=records[id];if(!r.open())continue;
            if(lookup(r.key())!=id)throw std::logic_error("rank reclaim lost live best-g");
            grouped.push(id,r.g(),r.h());count_add(r.g()+r.h());
        }
        retired_active=retired.enabled();
        return old_size-kept;
    }
    uint64_t retired_write_count()const{return retired_writes;}
    uint64_t retired_replacement_count()const{return retired_replacements;}
    void reweight(double w,int target=-1) {
        if(target==potential_target&&(target>=0||w==weight)){weight=w;return;}
        weight=w;potential_target=target;
        if(grouped_open){grouped.reweight(w,target);return;}
        std::vector<Entry> entries; entries.reserve(compact?records.size():best_g.size());
        for(uint32_t id=0;id<records.size();++id) if(live(id)) {
            const auto& r=records[id]; entries.push_back({priority(r.g(),r.h()),r.h(),id});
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
            if(id!=NONE&&size_t(records[id].g())+original.size()-i<best){
                best=size_t(records[id].g())+original.size()-i;best_id=id;best_cut=i;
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
            // Evaluate at most four live records, every stride-th candidate,
            // after first solution. Swap only inside the same (g,h) bucket.
            if(rank_stride&&result.found&&++rank_ticks%rank_stride==0){
                ++result.rank_attempts;
                bool changed=grouped.prefer(4,[&](uint32_t candidate){
                    const auto& a=records[candidate];
                    if(!live(candidate)||uint64_t(a.g())+a.h()>=uint64_t(upper))return std::numeric_limits<double>::infinity();
                    ++result.rank_evaluated;return residual_order_score(heuristic.pdbs[0],unpack(a.key()),a.h(),rank_model);
                });
                result.rank_changed+=changed;
            }
            uint32_t id=open_top();
            Record r=records[id];
            if(r.g()+r.h()>=static_cast<uint32_t>(upper)){open_pop();close(id);continue;}
            // Only proof of the strict improvement threshold is needed.
            // A failed/unsampled proof changes neither h nor OPEN.
            if(look_depth&&result.found&&uint64_t(upper)-r.g()-r.h()<=2){
                int target=upper-int(r.g());
                bool proved=bound_cache->get(r.key())>=target;
                if(proved)++result.look_cache_prunes;
                else if(++look_ticks%8==0){
                    ++result.look_attempts;
                    Board b=unpack(r.key());
                    proved=p24look::threshold(b,r.blank_pos(),-1,int(look_depth),target,r.h(),heuristic,result.look_evals);
                    if(proved){++result.look_proved;bound_cache->raise(r.key(),target);}
                }
                if(proved){open_pop();close(id);continue;}
            }
            // Preserve cheap evaluation until an incumbent exists.  Window 0
            // checks all expansion candidates; positive windows only near the bound.
            if(dual_lazy_window>=0&&result.found&&!dual_checked[id]&&
               (dual_lazy_window==0||uint64_t(upper)-r.g()-r.h()<=uint64_t(dual_lazy_window))){
                dual_checked[id]=1;
                ++result.dual_lazy_evaluated;
                int strong=std::max<int>(r.h(),heuristic.dual_mixed_bound(unpack(r.key())));
                if(strong>r.h()){
                    ++result.dual_lazy_raised;
                    // Remove the old priority and lower-bucket count before mutating h.
                    // No duplicate queue entry is left behind for this live record.
                    open_pop();close(id);records[id].set_h(static_cast<uint16_t>(strong));
                    if(uint64_t(r.g())+strong>=uint64_t(upper)){++result.dual_lazy_pruned;continue;}
                    records[id].set_open(true);grouped.push(id,r.g(),static_cast<uint16_t>(strong));count_add(r.g()+strong);
                    ++result.dual_lazy_requeued;continue;
                }
            }
            // A reverse meeting gives only a feasible suffix. Keep this node
            // OPEN: unlike an exact perimeter, the suffix cannot justify pruning.
            if(reverse_frontier&&unsigned(r.h())<=reverse_frontier->depth_bound()){
                int d=reverse_frontier->distance(r.key());
                if(d>=0&&size_t(r.g())+d<size_t(upper)){
                    auto p=path(id)+reverse_frontier->suffix(r.key());
                    if(p.size()!=size_t(r.g())+d||!replay(start,p))throw std::logic_error("invalid bidirectional meeting");
                    result.path=std::move(p);result.found=true;++result.meetings;
                    return Stop::goal;
                }
            }
            // An exact suffix closes this record safely: every continuation
            // through it is at least as long as g + exact distance.
            // A later lower-g arrival still reopens the state.
            if(perimeter&&r.h()<=perimeter->depth()){
                int d=perimeter->distance(r.key());
                if(d>=0){
                    open_pop();close(id);
                    if(size_t(r.g())+d<static_cast<size_t>(upper)){
                        auto p=path(id)+perimeter->suffix(r.key());
                        if(p.size()!=size_t(r.g())+d||!replay(start,p))throw std::logic_error("invalid perimeter solution");
                        result.path=std::move(p);result.found=true;return Stop::goal;
                    }
                    continue;
                }
            }
            Board b=unpack(r.key());
            if(r.h()==0 && b==goal()){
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
            RootPatternTracker::Projections projections{};if(tracker)projections=tracker->project(b);
            int z=fast_state?r.blank_pos():blank(b);if(tracker)r.set_tracked(tracker->refresh(r.tracked(),projections,z));bool reset_done=false;if(incremental&&!fast_state){evaluator.reset(b);reset_done=true;}
            // Cache unconditional bounds only. Include the inverse parent
            // in the backup even though normal search skips that edge.
            bool backup=bound_window&&bound_cache&&result.found&&uint64_t(r.g())+r.h()+bound_window>=uint64_t(upper);
            int neighbor_min=INT_MAX;
            auto cached=[&](Key key,int h){
                int v=bound_cache->get(key);
                if(v>h){++result.bound_cache_hits;return v;}
                return h;
            };
            // Count actual outcomes, not inferred from peak record count.
            const bool profile=result.branch_profile;
            unsigned duplicates=0,cuts=0,fresh=0,better=0;
            for(int i=0;i<4;++i){
                int m=(i+move_offset)%4;
                if(r.move()!=255 && m==(r.move()^1)){
                    if(backup){const auto& p=records[r.parent()];neighbor_min=std::min(neighbor_min,cached(p.key(),p.h()));}
                    continue;
                }
                int p=neighbor(z,m);if(p<0)continue;
                int tile=b[p];std::swap(b[z],b[p]);Key k=fast_state?moved_key(r.key(),z,p,tile):pack(b);uint32_t g=r.g()+1;
                uint32_t old=lookup(k);
                // Only a forgotten closed prefix from this workspace may
                // dominate a new arrival. Exact key comparison is mandatory.
                if(old==NONE&&retired_active&&retired.get(k)<=g){
                    ++result.retired_hits;if(profile)++duplicates;
                    std::swap(b[z],b[p]);continue;
                }
                if(old==NONE||records[old].g()>g){
                    int h;
                    if(fast_state&&old!=NONE)h=records[old].h();
                    else{
                        if(incremental&&!reset_done){std::swap(b[z],b[p]);evaluator.reset(b);std::swap(b[z],b[p]);reset_done=true;}
                        h=incremental?evaluator.after(b,tile,p,z):heuristic(b);
                    }
                    if(bound_window&&bound_cache&&result.found&&(backup||uint64_t(g)+h+bound_window>=uint64_t(upper)))h=cached(k,h);
                    if(backup)neighbor_min=std::min(neighbor_min,h);
                    RootPatternTracker::Packed tracked=tracker?tracker->after(r.tracked(),projections,tile,p,z):RootPatternTracker::Packed{};
                    if(tracker){++result.root_pattern_evaluated;int gain=RootPatternTracker::sum(tracked)-h;if(gain>0){++result.root_pattern_stronger;result.root_pattern_gain_sum+=gain;h+=gain;}}
                    if(g+h<static_cast<uint32_t>(upper)){
                        add(k,id,g,h,m,uint8_t(p),tracked,dual_lazy_window>=0&&fast_state&&old!=NONE&&dual_checked[old]);
                        if(profile){if(old==NONE)++fresh;else ++better;}
                    }else if(profile)++cuts;
                }else{
                    if(profile)++duplicates;
                    if(backup)neighbor_min=std::min(neighbor_min,cached(k,records[old].h()));
                }
                std::swap(b[z],b[p]);
            }
            if(profile)result.branches[result.found?1:0].add(z,r.move()!=255,duplicates,cuts,fresh,better);
            if(backup){
                ++result.bound_backups;
                if(neighbor_min==INT_MAX)throw std::logic_error("empty Bellman neighborhood");
                int v=neighbor_min+1;
                if(v>r.h()&&bound_cache->raise(r.key(),v))++result.bound_cache_writes;
            }
            result.peak_nodes=std::max(result.peak_nodes,records.size()+(reverse_frontier?reverse_frontier->size():0));
        }
    }
};
using AnytimeWorkspace=AnytimeWorkspaceImpl<false>;
}
