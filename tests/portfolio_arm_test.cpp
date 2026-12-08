#include "portfolio_arm.hpp"
#include <iostream>
#include <random>
#include <stdexcept>
int main(){
 std::mt19937 rng(241209);unsigned n=0;
 for(unsigned m=0;m<8;++m){bool c=m&1,r=m&2,e=m&4;if(p24::portfolio_switch_due(c,r,e)!=(c||(!c&&r&&e)))throw std::logic_error("switch truth table");++n;}
 for(unsigned k=0;k<100000;++k){std::array<unsigned,6> trials{};std::array<double,6> rewards{};for(unsigned i=0;i<6;++i){trials[i]=rng()%100;rewards[i]=trials[i]*(rng()%101)/10.;}unsigned arm=rng()%6,expected=arm,total=0;for(auto x:trials)total+=x;double best=-1e30;for(unsigned i=0;i<6;++i){if(i==arm)continue;double score=trials[i]?rewards[i]/trials[i]+std::sqrt(2.0*std::log(double(total)+1)/trials[i]):1e6-double(i)*0.001;if(score>best){best=score;expected=i;}}auto actual=p24::next_portfolio_arm(arm,trials,rewards);if(actual!=expected||actual==arm||actual>=6)throw std::logic_error("arm mismatch");++n;}
 std::array<unsigned,6> empty{};std::array<double,6> rewards{};if(p24::next_portfolio_arm(0,empty,rewards)!=1||p24::next_portfolio_arm(1,empty,rewards)!=0)throw std::logic_error("tie policy");std::cout<<"PASS checks="<<n+2<<'\n';
}
