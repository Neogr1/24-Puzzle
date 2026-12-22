#pragma once
#include "local.hpp"
static const LocalRank ranker{};
template<bool Learned,typename Scoring=LocalRank>
std::string multi_pass(const Input& c,const Heuristic& h,const Scoring* scoring=&ranker,int arm=Learned?9:8,const LocalRank* alternate=nullptr){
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
        int period=0;
        const auto* current=scoring;
        if constexpr(std::is_same_v<Scoring,LocalRank>)if(alternate){
            // Save the original four broad starts. Change the score and the
            // crossing schedule afterwards, retaining only shorter paths.
            if(t.passes<4)current=&ranker;
            switch(t.passes){
                case 4:width=16384; first=0;break;
                case 5:width=16384; first=0;period=16;current=alternate;break;
                case 6:width=16384; first=0;period=32;current=alternate;break;
                case 7:width=16384; first=8;break;
                case 8:width=16384; first=181;break;
                case 9:width=8192; first=0;period=32;current=&ranker;break;
                case 10:width=32768; first=181;current=&ranker;break;
                case 11:width=32768; first=0;current=&ranker;break;
                case 12:width=32768; first=-8;current=alternate;break;
                case 13:width=32768; first=8;current=alternate;break;
            }
        }
        if(r.found&&(int(r.path.size())<=r.lower||seconds_left(end)<.02))break;
        int upper=r.found?int(r.path.size()):181;
        auto ans=[&](){
            if constexpr(Learned)return moving::run<true>(*atlas,c.b,width,first,period,upper,end,current);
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
    s<<std::fixed<<std::setprecision(6)<<c.id<<','<<arm<<','<<c.known<<','<<t.seed<<",-1,"<<t.relative<<','<<r.path.size()<<','<<r.path.size()<<','<<r.lower<<','<<t.elapsed<<",0,0,"<<t.elapsed<<','<<t.beam_e<<",0,0,"<<t.passes<<','<<u.ru_maxrss<<','<<r.path;
    return s.str();
}
