#pragma once
#include <array>
#include <cmath>
#include <cstddef>
namespace p24 {
template<std::size_t N> unsigned next_portfolio_arm(unsigned arm,const std::array<unsigned,N>& trials,const std::array<double,N>& rewards){
 unsigned total=0;for(auto n:trials)total+=n;unsigned chosen=arm;double best=-1e30;
 for(unsigned i=0;i<N;++i){if(i==arm)continue;double score=trials[i]?rewards[i]/trials[i]+std::sqrt(2.0*std::log(double(total)+1)/trials[i]):1e6-double(i)*0.001;if(score>best){best=score;chosen=i;}}
 return chosen;
}
constexpr bool portfolio_switch_due(bool capped,bool reclaimed,bool rearm){return capped||(reclaimed&&rearm);}
}
