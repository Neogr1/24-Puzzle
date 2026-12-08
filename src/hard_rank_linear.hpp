#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
namespace p24 {
// Frozen train/validation fits, actual PDB artifact 16172279096.
// Order scores only. Never admissible bounds.
inline double hard_rank_full(const std::array<double,12>& x){
 constexpr std::array<double,12> w{-0.0055679133828029793,0.28839602691833222,-0.059476283953389768,-0.0024650102748060092,-0.0048733025369434302,-0.38872915389272139,0.25725470889204582,0.014861940560893429,0.011318266577649278,0.38457757098373102,-0.17028679659486085,-0.0030432715580160511};
 double v=-1.0231569478135052;for(size_t i=0;i<x.size();++i)v+=w[i]*x[i];return std::max(0.,v);
}
inline double hard_rank_cheap(int md,int lc,int h,int misplaced,int blank_dist){
 return std::max(0.,-1.616575198916967+0.036147241217365435*md+0.078693050947177809*lc+0.076750249790220673*h-0.068665388554485396*misplaced-0.01697679050689832*blank_dist);
}
}
