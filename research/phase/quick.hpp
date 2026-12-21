#pragma once
#include "targeted_sequence_repair.hpp"
// Guard100-style control. Both arms have a 100 ms reserve for returning
// the solution. The control uses up to 100 ms of search time for repair.
template<bool Cache=false> std::string quick(const Input& c,const Heuristic& h,bool alt){
    auto start=Clock::now(),finish=start+std::chrono::milliseconds(4900);
    auto beam_end=finish-std::chrono::milliseconds(100);
    BeamStats st;Result r;r.lower=h(c.b);
    LayerBeam core(c.b,h,st,6),diverse(c.b,h,st,7);
    Trace t;
    const size_t widths[]={512,2048,8192,32768,65536};
    for(unsigned i=0;Clock::now()<beam_end&&(!r.found||int(r.path.size())>r.lower);i++){
        if(alt&&r.found&&i==3)break;
        (i%2?diverse:core).pass(widths[std::min(4u,i)],0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL,beam_end,r.path,r.found,r.lower);
    }
    t.beam_e=st.expanded;t.seed_s=-seconds_left(start);t.seed=r.path.size();
    if(!r.found)throw std::runtime_error("missing seed");
    auto mid=Clock::now();
    if(!alt&&int(r.path.size())>r.lower&&mid<finish){
        p24::srs::TargetStats stats;
        auto end=std::min(finish,mid+std::chrono::milliseconds(100));
        r.path=p24::srs::subpath_exact(c.b,r.path,std::min(end,mid+std::chrono::milliseconds(50)),stats,true,false);
        if(Clock::now()<end)r.path=p24::srs::residual_repair(c.b,r.path,end,stats,true,true,true);
    }
    if(alt){
        // Two reverse projections plus an unanchored best-first sweep.
        for(int first:{0,8}){
            if(int(r.path.size())<=r.lower||seconds_left(finish)<.1)break;
            auto ans=moving::run<Cache>(*atlas,c.b,8192,first,0,int(r.path.size()),finish);
            t.rev_e+=ans.expanded;t.passes++;
            if(!ans.moves.empty())r.path=std::move(ans.moves);
        }
        t.relative=r.path.size();
        if(seconds_left(finish)>.2&&int(r.path.size())>r.lower)
            moving::reverse_best(c.b,r,t,finish,8000000);
    }
    t.rev_s=-seconds_left(mid);t.elapsed=-seconds_left(start);
    if(!replay(c.b,r.path)||int(r.path.size())<r.lower||int(r.path.size())<c.known||int(r.path.size())>t.seed)throw std::logic_error("quick path");
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    std::ostringstream s;
    s<<std::fixed<<std::setprecision(6)<<c.id<<','<<alt<<','<<c.known<<','<<t.seed<<",-1,"<<t.relative<<','<<r.path.size()<<','<<r.path.size()<<','<<r.lower<<','<<t.seed_s<<','<<t.rev_s<<",0,"<<t.elapsed<<','<<t.beam_e<<','<<t.rev_e<<",0,"<<t.passes<<','<<u.ru_maxrss<<','<<r.path;
    return s.str();
}
