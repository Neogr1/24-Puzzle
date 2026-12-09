#include "incumbent_checkpoints.hpp"
#include <iostream>
#include <random>
#include <limits>
#include <vector>
#include <utility>
using p24::IncumbentCheckpoints;
void check(bool x){if(!x)throw std::logic_error("checkpoint mismatch");}
int main(){
    IncumbentCheckpoints t; t.observe(140,.1); t.observe(120,.5); t.observe(122,.6); t.observe(110,5.); t.observe(100,30.0001);
    check(t.lengths==std::array<int,8>{140,120,120,120,110,110,110,110});
    IncumbentCheckpoints root;root.observe(0,0);for(auto x:root.lengths)check(x==0);
    std::mt19937 rng(241210);unsigned checks=0;
    for(int rep=0;rep<100000;++rep){
        IncumbentCheckpoints c;std::vector<std::pair<int,double>> events;double time=0;
        for(int k=0;k<40;++k){time+=double(rng()%2000)/1000.;int len=40+2*int(rng()%70);events.emplace_back(len,time);c.observe(len,time);}
        for(std::size_t i=0;i<c.times.size();++i){int best=-1;for(auto [len,s]:events)if(s<=c.times[i]&&(best<0||len<best))best=len;check(c.lengths[i]==best);++checks;}
    }
    unsigned rejected=0;for(auto [len,s]:{std::pair{-1,1.},std::pair{10,-1.},std::pair{10,std::numeric_limits<double>::quiet_NaN()}}){try{t.observe(len,s);}catch(const std::invalid_argument&){++rejected;}}check(rejected==3);
    std::cout<<"PASS checkpoint_checks="<<checks<<" events=4000000 rejected="<<rejected<<'\n';
}
