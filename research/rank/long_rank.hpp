#pragma once
// Same first 5 s portfolio, uninterrupted continuation until the largest
// two passes or 13 s. Remainder is reserved for the Rev8 final search.
void ranked_start(const Board& b,Time start,Trace& t,Result& r){
    const auto end=start+std::chrono::seconds(13);
    constexpr std::pair<int,int> schedule[]={
        {512,181},{2048,0},{8192,181},{8192,0},{8192,8},
        {16384,-8},{32768,181},{32768,0},{32768,8},{32768,-12},
        {65536,181},{65536,0}
    };
    for(auto [width,first]:schedule){
        if(r.found&&(int(r.path.size())<=r.lower||seconds_left(end)<.1))break;
        int upper=r.found?int(r.path.size()):181;
        auto ans=moving::run<true>(*atlas,b,width,first,0,upper,end,&ranker);
        ++t.passes;
        t.beam_e+=ans.expanded;
        if(!ans.moves.empty()){
            if(int(ans.moves.size())>=upper)throw std::logic_error("bad rank update");
            r.path=std::move(ans.moves);r.found=true;
        }
        if(!r.found)throw std::logic_error("no seed");
        if(t.passes==1)t.seed=r.path.size();
        if(t.passes<=4)t.relative=r.path.size();
    }
    t.seed_s=-seconds_left(start);
}
