#pragma once
#include "local.hpp"
static const LocalRank ranker{};
template<bool Learned>
std::string multi_pass(const Input& c,const Heuristic& h){
    auto start=Clock::now(),end=start+std::chrono::milliseconds(4900);
    Result r;
    r.lower=std::max(h(c.b),reverse_corner::lower(c.b,h));
    Trace t;
    constexpr std::pair<int,int> schedule[]={
        {512,181},{2048,0},{8192,181},{8192,0},{8192,8},
        {16384,-8},{32768,181},{32768,0},{32768,8},{32768,-12},
        {65536,181},{65536,0},{65536,12},{65536,-8}
    };
    for(auto [width,first]:schedule){
        if(r.found&&(int(r.path.size())<=r.lower||seconds_left(end)<.02))break;
        int upper=r.found?int(r.path.size()):181;
        auto ans=[&](){
            if constexpr(Learned)return moving::run<true>(*atlas,c.b,width,first,0,upper,end,&ranker);
            else return moving::run<true>(*atlas,c.b,width,first,0,upper,end);
        }();
        t.passes++;t.beam_e+=ans.expanded;
        if(!ans.moves.empty()){
            if(int(ans.moves.size())>=upper)throw std::logic_error("incumbent");
            r.path=std::move(ans.moves);r.found=true;
        }
        if(!r.found)throw std::logic_error("seed pass");
        if(t.passes==1)t.seed=r.path.size();
        if(t.passes<=4)t.relative=r.path.size();
    }
    if(!replay(c.b,r.path)||int(r.path.size())<std::max(r.lower,c.known)||c.known>=0&&r.lower>c.known)throw std::logic_error("bad path");
    t.elapsed=-seconds_left(start);
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    std::ostringstream s;
    s<<std::fixed<<std::setprecision(6)<<c.id<<','<<(Learned?9:8)<<','<<c.known<<','<<t.seed<<",-1,"<<t.relative<<','<<r.path.size()<<','<<r.path.size()<<','<<r.lower<<','<<t.elapsed<<",0,0,"<<t.elapsed<<','<<t.beam_e<<",0,0,"<<t.passes<<','<<u.ru_maxrss<<','<<r.path;
    return s.str();
}
