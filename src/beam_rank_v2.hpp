#pragma once
#include "ranked_beam_node.hpp"
namespace p24 {
// Frozen 11-feature linear model, train/validation artifact 16172279096.
// Only ranking, never a certified bound. Tile contributions absorb seven
// features into one table lookup; child updates modify only the moved tile.
inline constexpr std::array<double,12> rank_v2_weights{
    -0.9743362993755231,-0.1395590650759882,0.55994688119172331,
    -0.059247302511479381,-0.3734213616045568,-0.0088659028934521336,
    -0.17996443581563398,-0.13858686231162151,0.13173670994659417,
    -0.055054414241107255,0.071587676189124011,0.27351434037948391};
inline constexpr int rank_abs(int a){return a<0?-a:a;}
inline constexpr auto rank_v2_tiles=[]{
    std::array<std::array<double,N>,N> a{};
    const auto& w=rank_v2_weights;
    for(int t=0;t<BLANK;++t)for(int p=0;p<N;++p){
        int dr=rank_abs(t/5-p/5),dc=rank_abs(t%5-p%5),d=dr+dc;
        a[t][p]=w[4]*(d!=0)+w[6]*(dr!=0)+w[7]*(dc!=0)+w[8]*(dr!=0&&dc!=0)+w[9]*(d>=3)+w[10]*(d>=5)+w[11]*(d==1);
    }
    return a;
}();
inline double rank_v2_sum(const Board& b){
    double v=0;for(int p=0;p<N;++p)v+=rank_v2_tiles[b[p]][p];return v;
}
inline double rank_v2_score(double tile_sum,int md0,int lc,int h,int z){
    const auto& w=rank_v2_weights;return std::max(0.,w[0]+w[1]*md0+w[2]*lc+w[3]*h+w[5]*md(z,BLANK)+tile_sum);
}
inline unsigned rank_v2_quantize(double x){
    if(!(x>=0&&x<127.99))throw std::logic_error("rank v2 overflow");
    return unsigned(x*256+.5);
}
}
