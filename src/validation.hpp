#pragma once
#include "search.hpp"
#include <random>
namespace p24 {
// Check exact queue ordering and reweighting against the ordinary heap,
// including ties, additions after reweighting and empty/refilled buckets.
inline void test_grouped_open(){
    struct NodeKey{uint32_t g;uint16_t h;};
    GroupedOpen grouped;std::vector<NodeKey> keys;std::priority_queue<Item> ordinary;
    std::mt19937 rng(20261206);double w=1;
    auto add=[&](uint32_t g,uint16_t h){
        uint32_t id=keys.size();keys.push_back({g,h});ordinary.push({g+w*h,h,id});grouped.push(id,g,h);
    };
    auto pop=[&](){
        if(grouped.empty()!=ordinary.empty()||grouped.size()!=ordinary.size()||grouped.top()!=ordinary.top().id)
            throw std::logic_error("grouped OPEN ordering mismatch");
        grouped.pop();ordinary.pop();
    };
    for(int round=0;round<12;++round){
        for(int i=0;i<10000;++i)add(rng()%180,rng()%100);
        for(int i=0;i<5000;++i)pop();
        w=1.0+0.13*round;grouped.reweight(w);
        std::vector<Item> items;
        while(!ordinary.empty()){auto id=ordinary.top().id;ordinary.pop();auto k=keys[id];items.push_back({k.g+w*k.h,k.h,id});}
        ordinary=std::priority_queue<Item>(std::less<Item>(),std::move(items));
        for(int i=0;i<2000;++i)add(rng()%180,rng()%100);
    }
    while(!ordinary.empty())pop();
    if(!grouped.empty()||grouped.size()||grouped.buckets())throw std::logic_error("grouped OPEN drain mismatch");
    // Compare a complete workspace at fixed record budget, not wall-clock time.
    Heuristic h;Board b=goal();int z=BLANK,prev=-1;
    for(int i=0;i<80;++i){int m;do{m=rng()%4;}while(neighbor(z,m)<0||(prev>=0&&m==(prev^1)));int p=neighbor(z,m);std::swap(b[z],b[p]);z=p;prev=m;}
    AnytimeWorkspace a(b,h,50000,true,true,0,nullptr,true,true,false);
    AnytimeWorkspace c(b,h,50000,true,true,0,nullptr,true,true,true);
    Result x,y;
    for(double weight:{2.2,1.7,1.3,1.0}){
        a.reweight(weight);c.reweight(weight);
        auto sa=a.advance(Clock::now()+std::chrono::seconds(10),x);
        auto sc=c.advance(Clock::now()+std::chrono::seconds(10),y);
        if(sa==AnytimeWorkspace::Stop::deadline||sc==AnytimeWorkspace::Stop::deadline||
           sa!=sc||x.path!=y.path||x.found!=y.found||x.expanded!=y.expanded||x.peak_nodes!=y.peak_nodes||
           a.lower(x.found?int(x.path.size()):INT_MAX)!=c.lower(y.found?int(y.path.size()):INT_MAX))
            throw std::logic_error("grouped OPEN workspace mismatch");
    }
    // Fingerprint tags never replace full-key equality. Check the same trace.
    AnytimeWorkspace f(b,h,50000,true,true,0,nullptr,true,true,true,true);
    AnytimeWorkspace plain(b,h,50000,true,true,0,nullptr,true,true,true,false);
    Result fr,pr;
    for(double w:{2.2,1.7,1.3,1.0}){
        f.reweight(w);plain.reweight(w);
        auto fs=f.advance(Clock::now()+std::chrono::seconds(10),fr);
        auto ps=plain.advance(Clock::now()+std::chrono::seconds(10),pr);
        if(fs==AnytimeWorkspace::Stop::deadline||ps==AnytimeWorkspace::Stop::deadline||fs!=ps||
           fr.path!=pr.path||fr.expanded!=pr.expanded||fr.peak_nodes!=pr.peak_nodes||
           f.lower(fr.found?int(fr.path.size()):INT_MAX)!=plain.lower(pr.found?int(pr.path.size()):INT_MAX))
            throw std::logic_error("fingerprint workspace mismatch");
    }
    // Reclaim a fully bounded frontier; and exercise nonempty compaction on
    // a longer exact scramble, preserving certificate and replay.
    Board one=goal();std::swap(one[23],one[24]);
    AnytimeWorkspace closed(one,h,1000,true,true,0,nullptr,true,true,true,true);
    if(closed.reclaim(1)!=1||closed.lower(1)!=1)throw std::logic_error("reclaim fully pruned test");
    int upper=fr.found?int(fr.path.size()):INT_MAX;
    int lb=f.lower(upper);
    if(fr.found&&f.reclaim(upper)){
        if(f.lower(upper)<lb)throw std::logic_error("reclaim lower bound regression");
        auto st=f.advance(Clock::now()+std::chrono::seconds(1),fr);
        (void)st;
        if(!fr.found||!replay(b,fr.path)||fr.path.size()>size_t(upper)||f.lower(int(fr.path.size()))>int(fr.path.size()))
            throw std::logic_error("reclaim replay mismatch");
    }
    // Reverse suffixes must replay from their meeting state. A short
    // weighted reverse search may supply a feasible (nonoptimal) suffix.
    ReverseFrontier reverse(one,1000,Clock::now()+std::chrono::seconds(1));
    if(reverse.distance(pack(one))!=1||reverse.suffix(pack(one))!="R")
        throw std::logic_error("reverse suffix test");
    AnytimeWorkspace meeting(one,h,1000,true,true,0,nullptr,true,true,true,false,&reverse);
    Result meet;
    if(meeting.advance(Clock::now()+std::chrono::seconds(1),meet)!=AnytimeWorkspace::Stop::goal||
       meet.path!="R"||meet.meetings!=1||meeting.lower(1)!=1)
        throw std::logic_error("reverse meeting test");
    std::cout<<"PASS grouped OPEN ordering, fingerprint, reclaim and reverse checks\n";
}
// Independent breadth-first enumeration supplies exact distances, without a heuristic.
inline void validate(const Heuristic& h,int depth,int samples){
    if(depth<0||depth>18||samples<1)throw std::invalid_argument("validation depth 0..18 and positive sample count required");
    std::unordered_map<Key,int,Hash> distance;std::vector<Key> layer{pack(goal())};distance.emplace(layer[0],0);
    Perimeter tail(std::min(depth,10));size_t perimeter_checked=0;
    IncrementalHeuristic inc(h);LineCodes exact_lines;std::mt19937_64 rng(42);size_t tested=0,edges=0;
    for(int d=0;d<=depth;++d){std::vector<Key> next;int checked=0;for(Key k:layer){Board b=unpack(k);if(d<=tail.depth()){if(tail.distance(k)!=d||!replay(b,tail.suffix(k))||tail.suffix(k).size()!=size_t(d))throw std::logic_error("perimeter exact BFS mismatch");++perimeter_checked;}else if(tail.distance(k)!=-1)throw std::logic_error("perimeter depth mismatch");int hv=h(b);if(hv>d)throw std::logic_error("inadmissible heuristic");inc.reset(b);exact_lines.reset(b);if(exact_lines.value()!=line_conflict(b)-manhattan(b))throw std::logic_error("line code reset mismatch");if(inc.value()!=hv)throw std::logic_error("incremental reset mismatch");int z=blank(b);
        for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;int tile=b[p];Key before=pack(b);std::swap(b[z],b[p]);if(moved_key(before,z,p,tile)!=pack(b))throw std::logic_error("packed move mismatch");if(exact_lines.after(tile,p,z)!=line_conflict(b)-manhattan(b))throw std::logic_error("line code child mismatch");exact_lines.move(tile,p,z);if(exact_lines.value()!=line_conflict(b)-manhattan(b))throw std::logic_error("line code update mismatch");if(h.dynamic_partitions&&std::abs(h(b)-hv)>1)throw std::logic_error("dynamic consistency mismatch");if(inc.after(b,tile,p,z)!=h(b))throw std::logic_error("incremental child mismatch");inc.move(b,tile,p,z);if(inc.value()!=h(b))throw std::logic_error("incremental move mismatch");if(d<depth){Key child=pack(b);if(distance.emplace(child,d+1).second)next.push_back(child);}std::swap(b[z],b[p]);inc.move(b,tile,z,p);exact_lines.move(tile,z,p);if(exact_lines.value()!=line_conflict(b)-manhattan(b))throw std::logic_error("line code undo mismatch");if(inc.value()!=hv)throw std::logic_error("incremental undo mismatch");++edges;}
        if(checked<samples){Options o;o.weight=1;o.seconds=5;o.nodes=100000;auto a=solve(b,h,o);auto i=ida(b,h,o);if(!a.optimal||!i.optimal||a.path.size()!=size_t(d)||i.path.size()!=size_t(d)||!replay(b,a.path)||!replay(b,i.path))throw std::logic_error("exact BFS distance mismatch");o.weight=0;o.reuse=true;auto reused=solve(b,h,o);if(!reused.optimal||reused.path.size()!=size_t(d)||!replay(b,reused.path))throw std::logic_error("reuse exact BFS mismatch");o.reuse=false;o.adaptive=true;auto adaptive=solve(b,h,o);if(!adaptive.optimal||adaptive.path.size()!=size_t(d)||!replay(b,adaptive.path))throw std::logic_error("adaptive exact BFS mismatch");o.compact=true;o.opportunistic=true;auto compact=solve(b,h,o);if(!compact.optimal||compact.path.size()!=size_t(d)||!replay(b,compact.path))throw std::logic_error("compact exact BFS mismatch");o.opportunistic=false;o.portfolio=true;auto portfolio=solve(b,h,o);if(!portfolio.optimal||portfolio.path.size()!=size_t(d)||!replay(b,portfolio.path))throw std::logic_error("portfolio exact BFS mismatch");o.stitch=true;o.perimeter_depth=6;auto hybrid=solve(b,h,o);if(!hybrid.optimal||hybrid.path.size()!=size_t(d)||!replay(b,hybrid.path))throw std::logic_error("hybrid exact BFS mismatch");o.stitch=false;o.perimeter_depth=0;o.fast_state=true;o.bucket_lower=true;auto fast=solve(b,h,o);if(!fast.optimal||fast.path.size()!=size_t(d)||!replay(b,fast.path))throw std::logic_error("fast/bucket exact BFS mismatch");o.grouped_open=true;if(h.pdbs.size()==1&&!h.pdbs[0].component_mode&&h.pdbs[0].zero_mode&&(h.pdbs[0].groups.size()==4&&h.pdbs[0].groups[0].size()==6||h.pdbs[0].groups.size()==6&&h.pdbs[0].groups[0].size()==4)){
            RootPatternTracker tracker(b,h.pdbs[0],d%3,Clock::now()+std::chrono::seconds(1),1024,true,true);
            if(tracker.exact_groups!=tracker.group_count()||RootPatternTracker::sum(tracker.root())>d)throw std::logic_error("root pattern shallow solve");
            auto projection=tracker.project(b);for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;auto tracked=tracker.after(tracker.root(),projection,b[p],p,z);if(RootPatternTracker::sum(tracked)>d+1||((RootPatternTracker::sum(tracked)-d-1)&1))throw std::logic_error("root pattern child bound");}
            o.root_pattern_percent=10;o.root_pairing=d%3;o.root_cache=true;o.root_live_cache=true;auto tracked=solve(b,h,o);if(!tracked.optimal||tracked.lower!=d||tracked.path.size()!=size_t(d)||!replay(b,tracked.path))throw std::logic_error("root tracked BFS mismatch");o.root_pattern_percent=0;o.root_pairing=0;o.root_cache=false;o.root_live_cache=false;
        }auto grouped=solve(b,h,o);if(!grouped.optimal||grouped.path.size()!=size_t(d)||!replay(b,grouped.path))throw std::logic_error("grouped OPEN BFS mismatch");o.fingerprint_index=true;o.reclaim_open=true;auto compacted=solve(b,h,o);if(!compacted.optimal||compacted.lower!=d||compacted.path.size()!=size_t(d)||!replay(b,compacted.path))throw std::logic_error("reclaim BFS mismatch");o.reclaim_open=false;o.reverse_percent=10;auto bidir=solve(b,h,o);if(!bidir.optimal||bidir.lower!=d||bidir.path.size()!=size_t(d)||!replay(b,bidir.path))throw std::logic_error("reverse frontier BFS mismatch");o.reverse_percent=0;for(bool ascending:{false,true}){o.polish_percent=50;o.polish_ascending=ascending;auto polished=solve(b,h,o);if(!polished.optimal||polished.lower!=d||polished.path.size()!=size_t(d)||!replay(b,polished.path))throw std::logic_error("polish exact BFS mismatch");}o.polish_percent=0;o.polish_ascending=false;o.grouped_open=false;o.fingerprint_index=false;for(int mode:{1,2}){o.potential_mode=mode;o.stall_restart=mode==2;auto p=solve(b,h,o);if(!p.optimal||p.lower!=d||p.path.size()!=size_t(d)||!replay(b,p.path))throw std::logic_error("potential exact BFS mismatch");}o.nodes=32;o.seconds=0.003;auto limited=solve(b,h,o);if(limited.lower>d||(limited.found&&(limited.path.size()<size_t(d)||!replay(b,limited.path)))||(limited.optimal&&(!limited.found||limited.path.size()!=size_t(d))))throw std::logic_error("limited search certificate mismatch");++checked;}
        ++tested;
    }std::cout<<"depth="<<d<<" states="<<layer.size()<<" solver_checks="<<checked<<'\n';layer.swap(next);}
    if(perimeter_checked!=tail.size())throw std::logic_error("perimeter coverage mismatch");
    {Board b=goal();std::swap(b[23],b[24]);Options o;o.adaptive=true;o.compact=true;o.nodes=1000;AnytimeWorkspace w(b,h,o.nodes,true,true);Result r;r.found=true;r.path="RLR";if(!w.stitch(r)||r.path!="R"||!replay(b,r.path))throw std::logic_error("stitch checkpoint test");}
    // Force a nonoptimal incumbent to exercise potential ordering even on an easy board.
    for(bool buckets:{false,true}){Board b=goal();std::swap(b[23],b[24]);AnytimeWorkspace w(b,h,1000,true,true,0,nullptr,true,buckets);
        Result r;r.found=true;r.path="RLR";const int lb=w.lower(3);w.reweight(2.2,1);
        if(w.lower(3)!=lb)throw std::logic_error("potential changed lower bound");
        w.reweight(1.4);w.reweight(1.8,1);
        if(w.advance(Clock::now()+std::chrono::seconds(1),r)!=AnytimeWorkspace::Stop::goal||r.path!="R"||!replay(b,r.path)||w.lower(1)!=1)
            throw std::logic_error("potential incumbent test");
    }
    uint64_t refined_nodes=0;if(!refine_path(goal(),"LRLRLRLR",Clock::now()+std::chrono::seconds(1),refined_nodes).empty())throw std::logic_error("refinement cycle test");
    Board b=goal();inc.reset(b);exact_lines.reset(b);int z=BLANK;for(int i=0;i<100000;++i){int p=neighbor(z,rng()%4);if(p<0)continue;int tile=b[p];std::swap(b[z],b[p]);if(exact_lines.after(tile,p,z)!=line_conflict(b)-manhattan(b))throw std::logic_error("random line code child mismatch");exact_lines.move(tile,p,z);if(exact_lines.value()!=line_conflict(b)-manhattan(b))throw std::logic_error("random line code mismatch");if(inc.after(b,tile,p,z)!=h(b))throw std::logic_error("incremental child mismatch");inc.move(b,tile,p,z);if(inc.value()!=h(b))throw std::logic_error("random incremental mismatch");z=p;}
    std::cout<<"PASS states="<<tested<<" edges="<<edges<<" random_attempts=100000\n";
}
// Known exact shallow boards, with valid seeded incumbents. In particular,
 // force a strengthening/requeue at the root, and test lower-bound accounting
 // after both an optimal and a two-move-longer incumbent.
inline void validate_dual_lazy(const Heuristic& h,int window,int depth){
    if(depth<1||depth>12||window<0)throw std::invalid_argument("dual lazy validation depth 1..12");
    struct State{Board b;std::string path;};
    std::vector<State> layer{{goal(),{}}};std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    uint64_t evaluated=0,raised=0,pruned=0,requeued=0;size_t checked=0,gains=0;
    auto verify=[&](const State& s,bool extra){
        AnytimeWorkspace w(s.b,h,100000,true,true,0,nullptr,true,true,true,false,nullptr,nullptr,window);
        Result r;r.found=true;r.path=s.path+(extra?"LR":"");
        if(!replay(s.b,r.path))throw std::logic_error("lazy seeded incumbent replay");
        const int d=int(s.path.size());int lb=w.lower(int(r.path.size()));
        if(lb>d)throw std::logic_error("lazy initial lower");
        auto end=Clock::now()+std::chrono::seconds(5);w.reweight(1.0);
        while(w.lower(int(r.path.size()))<int(r.path.size())){
            auto st=w.advance(end,r);
            int v=w.lower(int(r.path.size()));
            if(v<lb||v>d||!replay(s.b,r.path)||r.path.size()<size_t(d))throw std::logic_error("lazy frontier certificate");
            lb=v;
            if(st==AnytimeWorkspace::Stop::deadline||st==AnytimeWorkspace::Stop::capacity)throw std::logic_error("lazy validation incomplete");
            if(st==AnytimeWorkspace::Stop::exhausted)break;
        }
        if(r.path.size()!=size_t(d)||w.lower(d)!=d||r.dual_lazy_raised!=r.dual_lazy_pruned+r.dual_lazy_requeued)throw std::logic_error("lazy exact distance or counters");
        evaluated+=r.dual_lazy_evaluated;raised+=r.dual_lazy_raised;pruned+=r.dual_lazy_pruned;requeued+=r.dual_lazy_requeued;++checked;
    };
    for(int d=0;d<=depth;++d){
        std::vector<State> next;int samples=0;
        for(const auto& s:layer){
            int cheap=h(s.b),strong=std::max(cheap,h.dual_mixed_bound(s.b));if(strong>d)throw std::logic_error("lazy bound inadmissible");
            if(samples++<2)verify(s,true);
            if(strong>cheap&&gains<16&&(window==0||d+2-cheap<=window)){verify(s,true);verify(s,false);++gains;}
            if(d==depth)continue;
            int z=blank(s.b);for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;Board c=s.b;std::swap(c[z],c[p]);if(seen.emplace(pack(c),d+1).second)next.push_back({c,std::string(1,LABEL[m^1])+s.path});}
        }
        layer.swap(next);
    }
    if(depth==12&&(!gains||!raised||!requeued))throw std::logic_error("lazy strengthening branch not exercised");
    std::cout<<"PASS lazy exact states="<<seen.size()<<" searches="<<checked<<" gain_cases="<<gains<<" evaluated="<<evaluated<<" raised="<<raised<<" pruned="<<pruned<<" requeued="<<requeued<<'\n';
}
inline void heuristic_bench(const Heuristic& h,int count,uint64_t seed){
    if(count<1)throw std::invalid_argument("positive move count required");
    std::mt19937_64 rng(seed);std::vector<int> moves;moves.reserve(count);int z=BLANK;for(int i=0;i<count;++i){int p;do{p=neighbor(z,rng()%4);}while(p<0);moves.push_back(p);z=p;}
    auto run=[&](bool incremental){Board b=goal();IncrementalHeuristic inc(h);inc.reset(b);int blank_pos=BLANK;uint64_t checksum=0;auto start=Clock::now();for(int p:moves){int tile=b[p];std::swap(b[blank_pos],b[p]);if(incremental){inc.move(b,tile,p,blank_pos);checksum+=inc.value();}else checksum+=h(b);blank_pos=p;}double sec=std::chrono::duration<double>(Clock::now()-start).count();std::cout<<(incremental?"incremental":"full")<<','<<count<<','<<sec<<','<<checksum<<'\n';return checksum;};
    std::cout<<"mode,moves,seconds,checksum\n";auto a=run(false),b=run(true);if(a!=b)throw std::logic_error("heuristic benchmark mismatch");
}
}
