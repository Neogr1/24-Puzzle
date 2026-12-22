#pragma once
#include "../rank/local.hpp"
// One additional ranker is fit solely to deviations which compete in a short
// beam. Combine coefficients in memory. Bounds are still computed by the PDBs.
inline p24::LocalRank blend(const p24::LocalRank& base,const p24::LocalRank& hard,int part){
    auto out=base;
    // 1=base + 1/2 delta, 2=base + delta, 3=hard-only.
    const int a=part==3?0:2,b=part==3?2:part;
    auto mix=[&](int x,int y){return a*x+b*y;};
    out.high=mix(base.high,hard.high);out.low=mix(base.low,hard.low);
    for(int i=0;i<10000;++i)out.sq[i]=mix(base.sq[i],hard.sq[i]);
    for(int i=0;i<25;++i)for(int j=0;j<25;++j)out.tile[i][j]=mix(base.tile[i][j],hard.tile[i][j]);
    return out;
}
