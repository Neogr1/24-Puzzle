#include "grouped_open.hpp"
#include <random>
#include <map>
#include <tuple>
#include <limits>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace p24;
int main(){
    GroupedOpen q;std::mt19937 rng(20261211);
    std::map<uint32_t,std::pair<uint32_t,uint16_t>> alive;
    uint32_t next=0;double w=1.4;size_t changed=0;
    auto verify=[&](){if(q.size()!=alive.size()||q.empty()!=alive.empty())throw std::logic_error("size mismatch");};
    auto reference=[&](){
        auto best=std::tuple<double,uint16_t,uint32_t,uint32_t>{std::numeric_limits<double>::infinity(),0,0,0};
        uint32_t id=0;for(auto [k,p]:alive){auto [g,h]=p;auto t=std::make_tuple(g+w*h,h,g,UINT32_MAX-k);if(t<best){best=t;id=k;}}return id;
    };
    for(int i=0;i<100000;++i){
        if(i%997==0){w=1.+(rng()%300)/100.;q.reweight(w);}
        if(alive.empty()||(alive.size()<500&&(rng()%2==0))){uint32_t g=rng()%30;uint16_t h=rng()%30;auto id=next++;alive.emplace(id,std::make_pair(g,h));q.push(id,g,h);}
        else{
            if(q.top()!=reference())throw std::logic_error("ordinary priority mismatch");
            if(i%3){
                auto best=std::numeric_limits<double>::infinity();uint32_t want=q.top();
                changed+=q.prefer_across(8,[&](uint32_t id,double f){
                    if(!alive.count(id))throw std::logic_error("missing candidate");
                    auto [g,h]=alive.at(id);if(f!=g+w*h)throw std::logic_error("priority mismatch");
                    double s=f-100.*(id%31);
                    if(s<best){best=s;want=id;}return s;
                });
                if(q.top()!=want)throw std::logic_error("selected mismatch");
            }
            if(alive.erase(q.top())!=1)throw std::logic_error("duplicate or dropped id");
            q.pop();
        }
        verify();
    }
    while(!alive.empty()){if(q.top()!=reference())throw std::logic_error("drain mismatch");alive.erase(q.top());q.pop();verify();}
    if(!changed)throw std::logic_error("no nonroot samples");
    std::cout<<"PASS 100000 operations; cross-bucket selections="<<changed<<'\n';
}
