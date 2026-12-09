#include "incumbent_policy.hpp"
#include <iostream>
#include <limits>
#include <random>
using namespace p24;
void check(bool x){if(!x)throw std::logic_error("incumbent policy test");}
int main(){
    IncumbentTrace t;check(t.updates==0&&t.first_length==-1&&t.best_seconds==-1);
    t.observe(100,.1);t.observe(100,.2);t.observe(102,.3);t.observe(98,.4);t.observe(94,.7);
    check(t.updates==3&&t.first_length==100&&t.best_length==94&&t.first_seconds==.1&&t.best_seconds==.7);
    IncumbentTrace root;root.observe(0,0);check(root.updates==1&&root.best_length==0);
    unsigned rejected=0;for(auto args:{std::pair{-1,1.},std::pair{90,-1.},std::pair{90,.1},std::pair{90,std::numeric_limits<double>::infinity()}}){try{t.observe(args.first,args.second);}catch(const std::invalid_argument&){++rejected;}}
    check(rejected==4);check(valid_post_weight(0)&&valid_post_weight(1)&&valid_post_weight(1.2)&&valid_post_weight(4));check(!valid_post_weight(.99)&&!valid_post_weight(4.01)&&!valid_post_weight(std::numeric_limits<double>::quiet_NaN()));
    std::mt19937 rng(241209);for(int i=0;i<100000;++i){double w=1+double(rng()%301)/100.;for(double f:{0.,1.,1.2}){check(incumbent_weight(w,f,false)==w);check(incumbent_weight(w,f,true)==(f==0?w:f));}}
    std::cout<<"PASS weight_checks=600000 trace_updates="<<t.updates<<" rejected="<<rejected<<'\n';
}
