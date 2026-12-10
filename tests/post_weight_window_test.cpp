#include "post_weight_window.hpp"
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
void check(bool x){if(!x)throw std::logic_error("window test");}
int main(){using namespace p24;std::mt19937 rng(241210);unsigned checks=0;
 for(int i=0;i<100000;++i){double t=(rng()%30001)/1000.;for(double w:{0.,1.4})for(bool found:{false,true})for(double end:{0.,2.,5.,10.}){bool expected=found&&w>0&&(end==0||t<end);check(post_weight_active(w,found,t,end)==expected);++checks;}}
 for(double end:{2.,5.,10.}){check(post_weight_active(1.4,true,std::nextafter(end,0.),end));check(!post_weight_active(1.4,true,end,end));check(!post_weight_active(1.4,true,std::nextafter(end,30.),end));checks+=3;}
 check(valid_post_window(0,0,30));check(valid_post_window(1.4,0,30));check(valid_post_window(1.4,5,30));check(!valid_post_window(0,5,30));check(!valid_post_window(1.4,-1,30));check(!valid_post_window(1.4,30,30));check(!valid_post_window(1.4,31,30));check(!valid_post_window(1.4,std::numeric_limits<double>::quiet_NaN(),30));checks+=8;
 std::cout<<"PASS window_checks="<<checks<<'\n';
}
