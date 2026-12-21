#pragma once
// Experimental 5 s policy, after running tools/instrument_width.py.
// Requires the fast-lines, lazy-partition, component-zero 6666 heuristic.
#include "search.hpp"
#include "timed_layer.hpp"
#include "reverse_corner.hpp"
namespace p24::backbeam5 {
struct Trial {
    std::string path, seed;
    int lower=0,source=-1,cut=-1;
    uint64_t expanded=0;
    double elapsed=0, prefix=0;
};
inline uint64_t salt(unsigned i){return 0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL;}
inline Options warm(double remaining,const std::string& incumbent){
    Options o;
    o.seconds=remaining;o.nodes=32000000;o.initial_path=incumbent;
    o.adaptive=o.compact=o.portfolio=o.packed_records=o.fast_state=true;
    o.bucket_lower=o.grouped_open=o.reserve_records=o.packed_reclaim_single_pass=true;
    o.packed_index=2;o.packed_reclaim_percent=20;o.branch_stats=true;
    o.post_weight=1.4;o.post_weight_until=std::min(2.,remaining*.4);
    return o;
}
inline Trial solve5(const Board& b,const Heuristic& h){
    const auto start=Clock::now(),end=start+std::chrono::milliseconds(4700);
    auto elapsed=[&]{return std::chrono::duration<double>(Clock::now()-start).count();};
    auto left=[&]{return std::chrono::duration<double>(end-Clock::now()).count();};
    Trial t;t.lower=h(b);
    std::string history[4];bool found=false;
    BeamStats stats;
    {
        LayerBeam normal(b,h,stats,6),diverse(b,h,stats,7);
        const size_t width[]={512,2048,8192,32768};
        for(int j=0;j<4&&Clock::now()<end&&(!found||int(t.path.size())>t.lower);++j){
            diverse.discount=j==3?20:-1;
            (j%2?diverse:normal).pass(width[j],salt(j),end,t.path,found,t.lower);
            if(j<3)history[j]=t.path;
        }
    }
    t.prefix=elapsed();
    if(!found||!replay(b,t.path))throw std::logic_error("missing beam seed");
    t.seed=history[3]=t.path;
    for(int j=3;j>=0&&left()>.10&&int(t.path.size())>t.lower;--j){
        const auto& p=history[j];
        if(p.empty())continue;
        auto cp=reverse_corner::first(b,p);
        if(!cp.found)continue;
        t.source=j;t.cut=int(cp.cut);
        auto rp=reverse_corner::normalize(cp.board);
        auto suffix=reverse_corner::to_reverse(p.substr(cp.cut),rp.rotation);
        int lb=h(rp.board);bool ok=true;
        LayerBeam normal(rp.board,h,stats,6),diverse(rp.board,h,stats,7);
        for(unsigned k=0;Clock::now()<end&&int(suffix.size())>lb;++k){
            auto& layer=k%2?diverse:normal;
            layer.discount=20;
            layer.pass(k==0?8192:k==1?32768:65536,salt(k+2),end,suffix,ok,lb);
            auto candidate=p.substr(0,cp.cut)+reverse_corner::from_reverse(suffix,rp.rotation);
            if(candidate.size()<t.path.size())t.path=std::move(candidate);
        }
        break; // A conditional suffix bound never certifies the entire board.
    }
    t.expanded=stats.expanded;
    double sec=left();
    if(sec>.10&&int(t.path.size())>t.lower){
        auto r=solve(b,h,warm(sec,t.path));
        if(!r.found||r.path.size()>t.path.size())throw std::logic_error("forward regression");
        t.path=r.path;t.expanded+=r.expanded;t.lower=std::max(t.lower,r.lower);
    }
    if(!replay(b,t.path)||t.lower>int(t.path.size()))throw std::logic_error("bad path");
    t.elapsed=elapsed();return t;
}
}
