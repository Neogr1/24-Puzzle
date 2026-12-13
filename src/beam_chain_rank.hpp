#pragma once
#include "beam_rank_v2.hpp"
namespace p24 {
// Static downhill arcs: blank p -> tile q if q->p reduces that tile's MD.
// On a simple blank path all not-yet-visited tile positions remain unchanged.
inline constexpr auto chain_adj=[]{
    std::array<std::array<int,4>,N> a{};
    for(int p=0;p<N;++p)for(int m=0;m<4;++m){
        int q=p+D[m];a[p][m]=q>=0&&q<N&&(m>=2||q/5==p/5)?q:-1;
    }return a;
}();
inline constexpr auto chain_down=[]{
    std::array<std::array<uint32_t,N>,N> a{};
    for(int t=0;t<BLANK;++t)for(int q=0;q<N;++q)for(int p:chain_adj[q])if(p>=0)
        if(rank_abs(t/5-p/5)+rank_abs(t%5-p%5)<rank_abs(t/5-q/5)+rank_abs(t%5-q%5))a[t][q]|=1u<<p;
    return a;
}();
inline int downhill_degree(const Board& b,int z){
    int n=0;for(int q:chain_adj[z])if(q>=0)n+=bool(chain_down[b[q]][q]&(1u<<z));return n;
}
inline int direct_chain(const Board& b,int z){
    uint32_t seen=1u<<z;int n=0;
    for(;;){int next=-1;for(int q:chain_adj[z])if(q>=0&&!(seen&(1u<<q))&&b[q]==z&&b[q]!=BLANK){next=q;break;}
        if(next<0)return n;
        z=next;seen|=1u<<z;++n;
    }
}
inline int downhill_path(const Board& b,int z,uint32_t seen,int left){
    if(!left)return 0;
    int best=0;for(int q:chain_adj[z])if(q>=0&&!(seen&(1u<<q))&&(chain_down[b[q]][q]&(1u<<z))){
        best=std::max(best,1+downhill_path(b,q,seen|(1u<<q),left-1));if(best==left)break;
    }return best;
}
// Fold global arc count (= wrong row + wrong column) into existing tile sum.
inline constexpr double chain_edge_coef(unsigned mode){return mode==4?0.0008020125134103068:-0.0008372132082743262;}
inline constexpr auto chain_tiles=[]{
    std::array<std::array<std::array<double,N>,N>,2> a{};
    for(unsigned k=0;k<2;++k)for(int t=0;t<N;++t)for(int p=0;p<N;++p)
        a[k][t][p]=rank_v2_tiles[t][p]+chain_edge_coef(k+4)*std::popcount(chain_down[t][p]);
    return a;
}();
inline double chain_sum(const Board& b,unsigned mode){
    double s=0;for(int p=0;p<N;++p)s+=chain_tiles[mode-4][b[p]][p];return s;
}
inline double chain_base(double sum,int md0,int lc,int h,int z){
    const auto& w=rank_v2_weights;
    return w[0]+w[1]*md0+w[2]*lc+w[3]*h+w[5]*md(z,BLANK)+sum;
}
inline double chain_local(const Board& b,int z,double s,unsigned mode){
    if(mode==4)s+=0.3215694423077339-0.22030419751472027*downhill_degree(b,z)-0.011193449045242576*direct_chain(b,z);
    else s+=0.49426770838632905-0.0730330678907805*downhill_degree(b,z)+0.0004227221284849833*direct_chain(b,z)-0.10601872597489809*downhill_path(b,z,1u<<z,4);
    return std::max(0.,s);
}
inline double chain_score(const Board& b,int z,double sum,int md0,int lc,int h,unsigned mode){
    return chain_local(b,z,chain_base(sum,md0,lc,h,z),mode);
}
 // Frozen correction selected on expanded training/validation splits.
 // The raw Chain4 score is corrected BEFORE clamping.
 inline double chain_interaction(const Board& b,int z,double base,int h,int conflict){
    const int D=downhill_degree(b,z),C=direct_chain(b,z),P=downhill_path(b,z,1u<<z,4);
    const double raw=base+.49426770838632905-.0730330678907805*D+.0004227221284849833*C-.10601872597489809*P;
    const double correction=.260702531054912+.006862649344317914+.004962074857224093*D+.0011763308500782545*C-.030090012766317644*P-.06203320054274774*D*h/100.-.06125964353662883*P*h/100.-.005471136221168631*D*P+.002319781800519295*D*D-.00805512478537729*P*P+.20542241837643327*conflict*P/10.;
    return std::max(0.,raw+correction);
 }
}
