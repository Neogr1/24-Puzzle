#pragma once
#include "backbeam5.hpp"
#include "join_layer.hpp"
namespace p24::join5 {
using backbeam5::Trial;
using backbeam5::salt;
inline Trial solve5(const Board& b,const Heuristic& h){
    const auto start=Clock::now(),end=start+std::chrono::milliseconds(4700);
    auto elapsed=[&]{return std::chrono::duration<double>(Clock::now()-start).count();};
    auto left=[&]{return std::chrono::duration<double>(end-Clock::now()).count();};
    Trial t;t.lower=h(b);
    bool found=false;
    BeamStats stats;
    {
        LayerBeam normal(b,h,stats,6),diverse(b,h,stats,7);
        const size_t width[]={512,2048,8192,32768};
        for(int j=0;j<4&&Clock::now()<end&&(!found||int(t.path.size())>t.lower);++j){
            diverse.discount=j==3?20:-1;
            (j%2?diverse:normal).pass(width[j],salt(j),end,t.path,found,t.lower);
        }
    }
    t.prefix=elapsed();
    if(!found||!replay(b,t.path))throw std::logic_error("missing beam seed");
    t.seed=t.path;
    if(left()>.10&&int(t.path.size())>t.lower){
        // Stay on the incumbent for as long as an anchor is reachable in 4 moves.
        Board anchor=b;std::string shift;
        auto dist=[](int p){return std::min(p/5,4-p/5)+std::min(p%5,4-p%5);};
        while(!reverse_corner::corner(blank(anchor))){
            int z=blank(anchor),pick=-1;
            for(int m=0;m<4;m++){
                int q=neighbor(z,m);
                if(q<0||int(shift.size())+1+dist(q)>4)continue;
                if(pick<0||dist(q)<dist(neighbor(z,pick)))pick=m;
                if(LABEL[m]==t.seed.at(shift.size())){pick=m;break;}
            }
            if(pick<0)throw std::logic_error("anchor");
            reverse_corner::step(anchor,pick);shift+=LABEL[pick];
        }
        auto rp=reverse_corner::normalize(anchor);
        // Transform the original start into the anchor's coordinates.
        Board destination=goal();
        for(auto it=shift.rbegin();it!=shift.rend();it++)
            reverse_corner::step(destination,reverse_corner::move_rotate(reverse_corner::move_id(*it)^1,rp.rotation));
        Rim rim(destination,end);
        auto back=reverse_corner::to_reverse(t.seed,rp.rotation);
        JoinBeam normal(rp.board,h,stats,6),diverse(rp.board,h,stats,7);
        bool ok=true;int lb=h(rp.board);
        for(int k=0;Clock::now()<end&&int(back.size())>t.lower&&int(back.size()+shift.size())>lb;k++){
            auto& layer=k%2?diverse:normal;
            layer.rim=&rim;layer.offset=int(shift.size());layer.discount=20;
            if(layer.pass(k==0?8192:k==1?32768:65536,salt(k+2),end,back,ok,lb)){
                auto p=reverse_corner::from_reverse(back,rp.rotation);
                if(!replay(b,p)||p.size()>=t.path.size())throw std::logic_error("join");
                t.path=std::move(p);
            }
        }
    }
    t.expanded=stats.expanded;
    if(!replay(b,t.path)||t.lower>int(t.path.size()))throw std::logic_error("bad path");
    t.elapsed=elapsed();return t;
}
}
