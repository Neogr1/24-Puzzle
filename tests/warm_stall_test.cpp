#include "warm_stall.hpp"
#include <random>
#include <iostream>
#include <stdexcept>
#include <limits>
void check(bool v){if(!v)throw std::logic_error("stall test");}
int main(){using namespace p24;std::mt19937 rng(241210);unsigned n=0;for(int i=0;i<100000;++i){WarmStall c;double t=0,last=-1;bool stopped=false;double s=i%2?.25:.5;for(int k=0;k<20;++k){t+=double(rng()%200)/1000.;if(rng()%4==0)last=t;if(last>=0&&t-last>=s)stopped=true;check(c.active(t,last,s)==!stopped);++n;}}WarmStall c;check(c.active(.1,-1,.25));check(c.active(.374,.125,.25));check(!c.active(.375,.125,.25));check(!c.active(.4,.4,.25));WarmStall off;check(off.active(100,0,0));check(valid_warm_stall(0,0,0));check(valid_warm_stall(.25,5,1.4));check(!valid_warm_stall(.25,0,1.4));check(!valid_warm_stall(.25,5,0));check(!valid_warm_stall(-1,5,1.4));check(!valid_warm_stall(.25,.25,1.4));check(!valid_warm_stall(std::numeric_limits<double>::quiet_NaN(),5,1.4));std::cout<<"PASS checks="<<n+12<<'\n';}
