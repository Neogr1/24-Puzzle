#pragma once
#include "../cross/run.hpp"
namespace moving {
#include "../transfer/bidirectional.hpp"
#include "../transfer/diverse.hpp"
#include "window.hpp"
}
inline std::string window_search(const Input& c,const Heuristic& h,int arm){
    const auto start=Clock::now(),end=start+std::chrono::milliseconds(4900);
    Result r;Trace t;
    r.lower=std::max(h(c.b),reverse_corner::lower(c.b,h));
    const moving::TwoEnds neutral{*atlas,edge_models[1],0,0};
    const moving::TwoEnds both{*atlas,edge_models[0],4,4};
    auto step=[&](Pass p,int cutoff=181,int ratio=1){
        if(r.found&&(int(r.path.size())<=r.lower||seconds_left(end)<.02))return false;
        int upper=r.found?int(r.path.size()):181;
        auto search=[&](const auto* score){
            return moving::run<true>(*atlas,c.b,p.w,p.f,p.p,upper,end,score);
        };
        moving::Window window{{edge_models[p.m==13?0:p.m==14?2:1],p.m==12?3:p.m==14?2:1,p.m==15?900:3200},cutoff,ratio};
        auto a=p.m>=11?search(&window):p.m==9?search(&neutral):p.m==10?search(&both):p.m<3?search(&edge_models[p.m]):
              p.m<6?search(p.m==3?&combined:p.m==4?&challenger:&ranker):
              search(p.m==6?&second_score:p.m==7?&smooth1:&smooth3);
        ++t.passes;t.beam_e+=a.expanded;
        if(!a.moves.empty()){
            if(int(a.moves.size())>=upper)throw std::logic_error("upper");
            r.path=std::move(a.moves);r.found=true;
        }
        if(!r.found)throw std::logic_error("missing solution");
        if(t.passes==1)t.seed=r.path.size();
        if(t.passes<=4)t.relative=r.path.size();
        return true;
    };
    for(auto p:opening)if(!step(p))break;
    if(arm!=28)throw std::invalid_argument("arm");
    for(int j=0;j<9;++j)if(!step(compact[j]))break;
    struct Attempt{Pass pass;int depth,ratio;};
    constexpr Attempt tail[]={
        {{9,-6,0,2048},181,1},{{15,-5,0,3072},40,32},{{10,-3,0,2048},181,1},
        {{13,4,0,12288},40,32},{compact[9],181,1},
        {{11,181,0,16384},60,8},{compact[10],181,1},
        {{11,0,24,8192},56,8},{{12,-8,0,16384},60,8},
        {{14,0,0,12288},72,8}
    };
    for(auto p:tail)if(!step(p.pass,p.depth,p.ratio))break;
    if(!replay(c.b,r.path)||int(r.path.size())<std::max(c.known,r.lower)||(c.known>=0&&r.lower>c.known))
        throw std::logic_error("bad path");
    t.elapsed=-seconds_left(start);
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    std::ostringstream s;
    s<<std::fixed<<std::setprecision(6)<<c.id<<','<<arm<<','<<c.known<<','<<t.seed<<",-1,"<<t.relative<<','<<r.path.size()<<','<<r.path.size()<<','<<r.lower<<','<<t.elapsed<<",0,0,"<<t.elapsed<<','<<t.beam_e<<",0,0,"<<t.passes<<','<<u.ru_maxrss<<','<<r.path;
    return s.str();
}
