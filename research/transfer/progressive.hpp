#pragma once
#include "../cross/run.hpp"
namespace moving {
#include "bidirectional.hpp"
#include "diverse.hpp"
}
inline void progressive(const Input& c,const Heuristic& h,std::ostream& out){
    const auto start=Clock::now();
    auto end=start+std::chrono::milliseconds(4900);
    Result r;Trace t;
    r.lower=std::max(h(c.b),reverse_corner::lower(c.b,h));
    const moving::TwoEnds neutral{*atlas,edge_models[1],0,0};
    const moving::TwoEnds both{*atlas,edge_models[0],4,4};
    const moving::Diverse lineage{edge_models[1],1,3200}, corners{edge_models[1],3,3200};
    const moving::Diverse hard{edge_models[0],1,3200},long_lag{edge_models[2],2,3200};
    auto step=[&](Pass p){
        if(r.found&&(int(r.path.size())<=r.lower||seconds_left(end)<.02))return false;
        int upper=r.found?int(r.path.size()):181;
        auto search=[&](const auto* score){
            return moving::run<true>(*atlas,c.b,p.w,p.f,p.p,upper,end,score);
        };
        auto a=p.m==13?search(&hard):p.m==14?search(&long_lag):p.m==11?search(&lineage):p.m==12?search(&corners):p.m==9?search(&neutral):p.m==10?search(&both):p.m<3?search(&edge_models[p.m]):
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
    for(auto p:compact)if(!step(p))break;
    auto checkpoint=[&](int arm){
        if(!replay(c.b,r.path)||int(r.path.size())<std::max(c.known,r.lower)||(c.known>=0&&r.lower>c.known))
        throw std::logic_error("bad path");
        t.elapsed=-seconds_left(start);
        struct rusage u{};getrusage(RUSAGE_SELF,&u);
        std::ostringstream s;
        s<<std::fixed<<std::setprecision(6)<<c.id<<','<<arm<<','<<c.known<<','<<t.seed<<",-1,"<<t.relative<<','<<r.path.size()<<','<<r.path.size()<<','<<r.lower<<','<<t.elapsed<<",0,0,"<<t.elapsed<<','<<t.beam_e<<",0,0,"<<t.passes<<','<<u.ru_maxrss<<','<<r.path;
        out<<s.str()<<std::endl;
    };
    checkpoint(25);
    // The 10-second diagnostic only continues from the same 5-second trajectory.
    end=start+std::chrono::milliseconds(9900);
    constexpr Pass extras[]={
        {13,4,0,12288},{11,181,0,16384},{12,-3,0,16384},{11,0,24,8192},{11,-5,0,3072},
        {9,-6,0,2048},{14,0,0,12288},{10,-3,0,8192},{10,0,28,2048}
    };
    for(auto p:extras)if(!step(p))break;
    checkpoint(27);
}
