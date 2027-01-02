#pragma once
// The controller sees only the best lengths after the seed, the narrow
// reverse pass, and the wide pair. No reference length or case ID.
template<class Step>
void schedule_rescues(int seed,int narrow,int wide,Step step,bool promote_wide=false){
    const bool stalled=narrow==wide;
    const bool middle=wide>=102 && wide<110;
    // A strong seed can mask progress. Keep the reverse diversity pass
    // even when the two wide searches do not beat the narrow ones.
    if(middle)step({16,0,0,8192});
    // Interleave the two interventions that otherwise run after several
    // million expansions. Give the reverse detour priority on long paths.
    if(wide>=110){
        step({12,-8,0,8192});
        step({11,181,0,16384},40,8);
    }
    if(stalled && narrow<seed)step(compact[12]);
    for(int j=0;j<6;++j)step(compact[j]);
    if(wide>=110){
        step({15,-5,0,2048});
        step({10,-3,0,2048});
    }else if(seed==wide){
        if(middle)step({11,0,24,8192},56,8);
        else{
            step({13,4,0,12288},40,32);
            step({11,181,0,16384},60,8);
        }
    }
    for(int j=6;j<9;++j)step(compact[j]);
    // When the opening cannot beat the seed, broaden from the other
    // end. Otherwise give forward search more room for alternatives.
    const int priority=promote_wide ? (seed==wide?14:13) : -1;
    if(priority>=0)step(compact[priority]);
    for(int j=9;j<12;++j)step(compact[j]);
    step({9,-6,0,2048});
    if(!(stalled && narrow<seed))step(compact[12]);
    for(int j=13;j<16;++j)if(j!=priority)step(compact[j]);
}
