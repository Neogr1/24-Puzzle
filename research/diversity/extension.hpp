#pragma once
#include "blend.hpp"

static const LocalRank challenger("research/diversity/delta.txt");
static const LocalRank combined=blend(ranker,challenger,2);

// These passes compete for part of the old final-search budget. No board
// numbers, stored optima, or reference paths enter the policy.
inline void extend_ranked(const Board& b, Time start, Trace& t, Result& r){
    const auto end=std::min(start+std::chrono::milliseconds(20250),
                            Clock::now()+std::chrono::milliseconds(7250));
    struct Pass{int first,period,width;const LocalRank* score;};
    const Pass schedule[]={
        {0,0,16384,&challenger},{0,16,16384,&combined},{0,32,16384,&combined},
        {8,0,16384,&challenger},{181,0,16384,&challenger},{0,32,8192,&ranker},
        {-8,0,16384,&combined},{0,24,16384,&ranker},
        {8,0,32768,&combined},{0,0,32768,&challenger}
    };
    // In this arm relative denotes the pre-extension length. rev is the
    // best length after all added passes, before the conventional tail.
    t.relative=int(r.path.size());
    for(const auto& pass:schedule){
        if(seconds_left(end)<.08||int(r.path.size())<=r.lower)break;
        auto ans=moving::run<true>(*atlas,b,pass.width,pass.first,pass.period,
                                   int(r.path.size()),end,pass.score);
        t.beam_e+=ans.expanded;t.passes++;
        if(!ans.moves.empty()){
            if(ans.moves.size()>=r.path.size()||!replay(b,ans.moves))throw std::logic_error("extension");
            r.path=std::move(ans.moves);
        }
    }
    t.seed_s=-seconds_left(start);
}
