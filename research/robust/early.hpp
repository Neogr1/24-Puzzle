#pragma once
#include "../cross/run.hpp"
#include "../consensus/schedule.hpp"
namespace moving {
#include "../transfer/bidirectional.hpp"
#include "../transfer/diverse.hpp"
#include "../taper/window.hpp"
#include "group.hpp"
#include "../relay/fork.hpp"
#include "../consensus/quota.hpp"
}
// Diagnostic mode records complete passes without a wall-clock cutoff.
// No timed run or web request supplies this sink.
struct PassRecord {
    Pass pass;
    int cutoff,ratio,upper;
    long long expanded;
    std::string improvement;
};
inline std::string early_search(const Input& c,const Heuristic& h,int arm,Result* answer=nullptr,Trace* stats=nullptr,
                                const FastEdge* opening_rank=nullptr,std::vector<PassRecord>* log=nullptr){
    if(opening_rank ? (arm<34 || arm>40) : arm!=33)throw std::invalid_argument("arm");
    const auto start=Clock::now(),end=log?Clock::time_point::max():start+std::chrono::milliseconds(4900);
    Result r;Trace t;int narrow=-1;
    r.lower=std::max(h(c.b),reverse_corner::lower(c.b,h));
    const moving::TwoEnds neutral{*atlas,edge_models[1],0,0};
    const moving::TwoEnds both{*atlas,edge_models[0],4,4};
    auto step=[&](Pass p,int cutoff=181,int ratio=1){
        if(r.found&&(int(r.path.size())<=r.lower||seconds_left(end)<.02))return false;
        int upper=r.found?int(r.path.size()):181;
        auto search=[&](const auto* score){
            return moving::run<true>(*atlas,c.b,p.w,p.f,p.p,upper,end,score);
        };
        moving::LocalWindow window{{{edge_models[p.m==13?0:(p.m==14||p.m==16)?2:1],p.m==12?3:p.m==14?2:1,p.m==16?10800:p.m==12||p.m==15?1400:3200},cutoff,ratio}};
        // Keep the shared frontier local to this one pair of reverse searches.
        const bool forked=arm>=36 && t.passes==3;
        const bool use_rank=opening_rank && t.passes<4 && (arm==34 || p.f==181);
        auto choose=[&](){
            if(arm==39 && t.passes==2){
                const moving::Quota quota{*opening_rank,edge_models[2],8};
                return search(&quota);
            }
            return forked?moving::fork_reverse(*atlas,c.b,p.w,upper,end,
              arm>=37?*opening_rank:edge_models[2],arm>=37?181:56):
              (use_rank || p.m==17)?search(opening_rank):p.m>=11?search(&window):p.m==9?search(&neutral):p.m==10?search(&both):p.m<3?search(&edge_models[p.m]):
              p.m<6?search(p.m==3?&combined:p.m==4?&challenger:&ranker):
              search(p.m==6?&second_score:p.m==7?&smooth1:&smooth3);
        };
        auto a=choose();
        if(log)log->push_back({p,cutoff,ratio,upper,a.expanded,a.moves});
        ++t.passes;t.beam_e+=a.expanded;
        if(!a.moves.empty()){
            if(int(a.moves.size())>=upper)throw std::logic_error("upper");
            r.path=std::move(a.moves);r.found=true;
        }
        if(!r.found)throw std::logic_error("missing solution");
        if(progress_enabled)search_progress(t.beam_e,r.lower,r.path.size(),0);
        if(t.passes==1)t.seed=r.path.size();
        if(t.passes==2)narrow=r.path.size();
        if(t.passes<=4)t.relative=r.path.size();
        return true;
    };
    for(auto p:opening){
        // Arm 35 keeps hard3 on reverse starts. On the wide reverse pass
        // change sides every 24 moves as in the standalone split probe.
        if(arm==35 && p.f==0 && p.w==8192)p.p=24;
        if(!step(p))break;
    }
    if(arm>=38){
        schedule_rescues(t.seed,narrow,t.relative,step,arm==40);
    }else{
        // Complement the hard3 branches with a pure trace reverse pass.
        if(arm==36)step({17,0,0,8192});
        int prefix=t.relative>=110?6:9;
        for(int j=0;j<prefix;++j)if(!step(compact[j]))break;
        // Use only progress observed in the opening passes. The initial length and
        // lower bound are observed before scheduling. No ID or reference labels.
        const bool plateau=t.seed==t.relative;
        const bool long_path=t.relative>=110;
        // Split near the mean length in the uniform pilot. Development choice.
        const bool short_stall=plateau && t.relative<102;
        if(long_path){
            step({15,-5,0,2048});
            step({10,-3,0,2048});
            step({11,181,0,16384},40,8);
            step({12,-8,0,8192});
        }else if(short_stall){
            step({13,4,0,12288},40,32);
            step({11,181,0,16384},60,8);

        }
        for(int j=prefix;j<9;++j)step(compact[j]);
        if(plateau && !short_stall && !long_path)step({11,0,24,8192},56,8);
        if(!plateau && t.relative>=102 && !long_path)step({16,0,0,8192});
        step(compact[9]);step(compact[10]);step(compact[11]);step({9,-6,0,2048});
        for(int j=12;j<16;++j)if(!step(compact[j]))break;
    }
    if(!replay(c.b,r.path)||int(r.path.size())<std::max(c.known,r.lower)||(c.known>=0&&r.lower>c.known))
        throw std::logic_error("bad path");
    t.elapsed=-seconds_left(start);
    if(answer)*answer=r;
    if(stats)*stats=t;
    struct rusage u{};getrusage(RUSAGE_SELF,&u);
    std::ostringstream s;
    s<<std::fixed<<std::setprecision(6)<<c.id<<','<<arm<<','<<c.known<<','<<t.seed<<",-1,"<<t.relative<<','<<r.path.size()<<','<<r.path.size()<<','<<r.lower<<','<<t.elapsed<<",0,0,"<<t.elapsed<<','<<t.beam_e<<",0,0,"<<t.passes<<','<<u.ru_maxrss<<','<<r.path;
    return s.str();
}
