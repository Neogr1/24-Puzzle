#pragma once
// Standalone ten-second test on a different computer. Schedule fixed before
// the 800-board results. Index 0=hard, 1=equal and 2=three-to-one.
inline std::string ten(const Input& c,const Heuristic& h){
    const auto start=Clock::now(),end=start+std::chrono::milliseconds(9870);
    Result r; Trace t;
    r.lower=std::max(h(c.b),reverse_corner::lower(c.b,h));
    struct Pass{int w,f,p,m;};
    const Pass sequence[]={
        {512,181,0,2},{2048,0,0,2},{8192,181,0,2},{8192,0,0,2},
        {8192,181,0,1},{8192,0,0,0},{8192,8,0,2},
        {16384,0,16,1},{16384,-8,0,2},{16384,0,32,2},
        {32768,181,0,2},{32768,0,0,1},{32768,8,0,0},
        {32768,-12,0,1},{65536,181,0,2},{65536,0,0,2}
    };
    for(auto pass:sequence){
        if(r.found&&(int(r.path.size())<=r.lower||seconds_left(end)<.04))break;
        int upper=r.found?int(r.path.size()):181;
        auto a=moving::run<true>(*atlas,c.b,pass.w,pass.f,pass.p,upper,end,&edge_models[pass.m]);
        ++t.passes;t.beam_e+=a.expanded;
        if(!a.moves.empty()){
            if(int(a.moves.size())>=upper)throw std::logic_error("upper");
            r.path=std::move(a.moves);r.found=true;
        }
        if(!r.found)throw std::logic_error("missing solution");
        if(t.passes==1)t.seed=r.path.size();
        if(t.passes<=4)t.relative=r.path.size();
    }
    if(!replay(c.b,r.path)||int(r.path.size())<std::max(c.known,r.lower)||(c.known>=0&&r.lower>c.known))
        throw std::logic_error("bad path");
    t.elapsed=-seconds_left(start);
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    std::ostringstream s;
    s<<std::fixed<<std::setprecision(6)<<c.id<<",20,"<<c.known<<','<<t.seed<<",-1,"<<t.relative<<','<<r.path.size()<<','<<r.path.size()<<','<<r.lower<<','<<t.elapsed<<",0,0,"<<t.elapsed<<','<<t.beam_e<<",0,0,"<<t.passes<<','<<u.ru_maxrss<<','<<r.path;
    return s.str();
}
