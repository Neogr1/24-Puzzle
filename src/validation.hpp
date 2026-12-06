#pragma once
#include "search.hpp"
#include <random>
namespace p24 {
// Independent breadth-first enumeration supplies exact distances, without a heuristic.
inline void validate(const Heuristic& h,int depth,int samples){
    if(depth<0||depth>18||samples<1)throw std::invalid_argument("validation depth 0..18 and positive sample count required");
    std::unordered_map<Key,int,Hash> distance;std::vector<Key> layer{pack(goal())};distance.emplace(layer[0],0);
    Perimeter tail(std::min(depth,10));size_t perimeter_checked=0;
    IncrementalHeuristic inc(h);LineCodes exact_lines;std::mt19937_64 rng(42);size_t tested=0,edges=0;
    for(int d=0;d<=depth;++d){std::vector<Key> next;int checked=0;for(Key k:layer){Board b=unpack(k);if(d<=tail.depth()){if(tail.distance(k)!=d||!replay(b,tail.suffix(k))||tail.suffix(k).size()!=size_t(d))throw std::logic_error("perimeter exact BFS mismatch");++perimeter_checked;}else if(tail.distance(k)!=-1)throw std::logic_error("perimeter depth mismatch");int hv=h(b);if(hv>d)throw std::logic_error("inadmissible heuristic");inc.reset(b);exact_lines.reset(b);if(exact_lines.value()!=line_conflict(b)-manhattan(b))throw std::logic_error("line code reset mismatch");if(inc.value()!=hv)throw std::logic_error("incremental reset mismatch");int z=blank(b);
        for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;int tile=b[p];Key before=pack(b);std::swap(b[z],b[p]);if(moved_key(before,z,p,tile)!=pack(b))throw std::logic_error("packed move mismatch");if(exact_lines.after(tile,p,z)!=line_conflict(b)-manhattan(b))throw std::logic_error("line code child mismatch");exact_lines.move(tile,p,z);if(exact_lines.value()!=line_conflict(b)-manhattan(b))throw std::logic_error("line code update mismatch");if(inc.after(b,tile,p,z)!=h(b))throw std::logic_error("incremental child mismatch");inc.move(b,tile,p,z);if(inc.value()!=h(b))throw std::logic_error("incremental move mismatch");if(d<depth){Key child=pack(b);if(distance.emplace(child,d+1).second)next.push_back(child);}std::swap(b[z],b[p]);inc.move(b,tile,z,p);exact_lines.move(tile,z,p);if(exact_lines.value()!=line_conflict(b)-manhattan(b))throw std::logic_error("line code undo mismatch");if(inc.value()!=hv)throw std::logic_error("incremental undo mismatch");++edges;}
        if(checked<samples){Options o;o.weight=1;o.seconds=5;o.nodes=100000;auto a=solve(b,h,o);auto i=ida(b,h,o);if(!a.optimal||!i.optimal||a.path.size()!=size_t(d)||i.path.size()!=size_t(d)||!replay(b,a.path)||!replay(b,i.path))throw std::logic_error("exact BFS distance mismatch");o.weight=0;o.reuse=true;auto reused=solve(b,h,o);if(!reused.optimal||reused.path.size()!=size_t(d)||!replay(b,reused.path))throw std::logic_error("reuse exact BFS mismatch");o.reuse=false;o.adaptive=true;auto adaptive=solve(b,h,o);if(!adaptive.optimal||adaptive.path.size()!=size_t(d)||!replay(b,adaptive.path))throw std::logic_error("adaptive exact BFS mismatch");o.compact=true;o.opportunistic=true;auto compact=solve(b,h,o);if(!compact.optimal||compact.path.size()!=size_t(d)||!replay(b,compact.path))throw std::logic_error("compact exact BFS mismatch");o.opportunistic=false;o.portfolio=true;auto portfolio=solve(b,h,o);if(!portfolio.optimal||portfolio.path.size()!=size_t(d)||!replay(b,portfolio.path))throw std::logic_error("portfolio exact BFS mismatch");o.stitch=true;o.perimeter_depth=6;auto hybrid=solve(b,h,o);if(!hybrid.optimal||hybrid.path.size()!=size_t(d)||!replay(b,hybrid.path))throw std::logic_error("hybrid exact BFS mismatch");o.stitch=false;o.perimeter_depth=0;o.fast_state=true;o.bucket_lower=true;auto fast=solve(b,h,o);if(!fast.optimal||fast.path.size()!=size_t(d)||!replay(b,fast.path))throw std::logic_error("fast/bucket exact BFS mismatch");for(int mode:{1,2}){o.potential_mode=mode;o.stall_restart=mode==2;auto p=solve(b,h,o);if(!p.optimal||p.lower!=d||p.path.size()!=size_t(d)||!replay(b,p.path))throw std::logic_error("potential exact BFS mismatch");}o.nodes=32;o.seconds=0.003;auto limited=solve(b,h,o);if(limited.lower>d||(limited.found&&(limited.path.size()<size_t(d)||!replay(b,limited.path)))||(limited.optimal&&(!limited.found||limited.path.size()!=size_t(d))))throw std::logic_error("limited search certificate mismatch");++checked;}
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
inline void heuristic_bench(const Heuristic& h,int count,uint64_t seed){
    if(count<1)throw std::invalid_argument("positive move count required");
    std::mt19937_64 rng(seed);std::vector<int> moves;moves.reserve(count);int z=BLANK;for(int i=0;i<count;++i){int p;do{p=neighbor(z,rng()%4);}while(p<0);moves.push_back(p);z=p;}
    auto run=[&](bool incremental){Board b=goal();IncrementalHeuristic inc(h);inc.reset(b);int blank_pos=BLANK;uint64_t checksum=0;auto start=Clock::now();for(int p:moves){int tile=b[p];std::swap(b[blank_pos],b[p]);if(incremental){inc.move(b,tile,p,blank_pos);checksum+=inc.value();}else checksum+=h(b);blank_pos=p;}double sec=std::chrono::duration<double>(Clock::now()-start).count();std::cout<<(incremental?"incremental":"full")<<','<<count<<','<<sec<<','<<checksum<<'\n';return checksum;};
    std::cout<<"mode,moves,seconds,checksum\n";auto a=run(false),b=run(true);if(a!=b)throw std::logic_error("heuristic benchmark mismatch");
}
}
