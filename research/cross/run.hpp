#pragma once
#include "second.hpp"
#include "policy.hpp"
static const Second second_score;
static const Second smooth1=soften(second_score,FastEdge(easy_edge),1);
static const Second smooth3=soften(second_score,FastEdge(easy_edge),3);
inline std::string cross_search(const Input& c,const Heuristic& h,int arm){
    const auto start=Clock::now(),end=start+std::chrono::milliseconds(4900);
    Result r;Trace t;
    r.lower=std::max(h(c.b),reverse_corner::lower(c.b,h));
    auto step=[&](Pass p){
        if(r.found&&(int(r.path.size())<=r.lower||seconds_left(end)<.02))return false;
        int upper=r.found?int(r.path.size()):181;
        auto search=[&](const auto* score){
            return moving::run<true>(*atlas,c.b,p.w,p.f,p.p,upper,end,score);
        };
        auto a=p.m<3?search(&edge_models[p.m]):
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
    auto play=[&](const auto& sched){for(auto p:sched)if(!step(p))return false;return true;};
    if(arm==21)play(classic);
    else if(arm==22)play(primary);
    else if(arm==23)play(alternative);
    else if(arm==24)play(shifted);
    else if(arm==25)play(compact);
    else throw std::invalid_argument("unknown schedule");
    if(!replay(c.b,r.path)||int(r.path.size())<std::max(c.known,r.lower)||(c.known>=0&&r.lower>c.known))
        throw std::logic_error("bad path");
    t.elapsed=-seconds_left(start);
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    std::ostringstream s;
    s<<std::fixed<<std::setprecision(6)<<c.id<<','<<arm<<','<<c.known<<','<<t.seed<<",-1,"<<t.relative<<','<<r.path.size()<<','<<r.path.size()<<','<<r.lower<<','<<t.elapsed<<",0,0,"<<t.elapsed<<','<<t.beam_e<<",0,0,"<<t.passes<<','<<u.ru_maxrss<<','<<r.path;
    return s.str();
}
