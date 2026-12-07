#pragma once
#include "pdb.hpp"
#include <deque>

namespace p24 {
// Independent 0-1 BFS over explicit blank positions, not components.
// Exhaustively compare the minimum and the zero-aware distance for 3 tiles.
inline void test_zero_aware(){
    const std::vector<int> group{0,1,5};const int k=group.size(),bits=5*k;
    const U64 mask=(U64(1)<<bits)-1;
    ZeroAware extra;auto base=generate(group,&extra);U64 goal_id=0;
    for(int t:group)goal_id=(goal_id<<5)|t;
    std::vector<uint8_t> exact(entries(k)*25,255);std::deque<U64> q;
    exact[rank(goal_id,k)*25+BLANK]=0;q.push_back((U64(BLANK)<<bits)|goal_id);
    while(!q.empty()){
        U64 s=q.front();q.pop_front();U64 id=s&mask;int z=s>>bits;
        int distance=exact[rank(id,k)*25+z];
        for(int m=0;m<4;++m){
            int p=neighbor(z,m);if(p<0)continue;
            U64 child=id;int cost=0;
            for(int i=0;i<k;++i)if(((id>>(5*i))&31)==unsigned(p)){
                child=(id&~(U64(31)<<(5*i)))|(U64(z)<<(5*i));cost=1;break;
            }
            auto& d=exact[rank(child,k)*25+p];
            if(distance+cost<d){d=distance+cost;if(cost)q.push_back((U64(p)<<bits)|child);else q.push_front((U64(p)<<bits)|child);}
        }
    }
    ZeroAware direct=extra;direct.enable_direct(base);
    auto source=extra;auto component=ComponentSupplement::build(std::move(source),base,k,std::make_shared<ComponentRank>(k));
    size_t checked=0,stronger=0;
    for(size_t i=0;i<base.size();++i){
        int minimum=255;
        for(int z=0;z<25;++z){
            int d=exact[i*25+z];if(d==255)continue;
            minimum=std::min(minimum,d);++checked;
            if(extra.lookup(i,z,base[i])!=d||direct.lookup(i,z,base[i])!=d||component.lookup(i,component_unrank(i,k),z,base[i])!=d)throw std::logic_error("zero-aware explicit BFS mismatch");
            if(d>base[i])++stronger;
        }
        if(minimum!=base[i])throw std::logic_error("blank-independent minimum mismatch");
    }
    if(checked!=entries(k)*(25-k)||stronger==0)throw std::logic_error("zero-aware coverage");
    // Exercise singletons, multiple components, odd distances and escaped high distances.
    ZeroAware synthetic;
    std::vector<uint8_t> small_base{4,5,6,7};
    synthetic.records={ZeroAware::record(0,1,6),ZeroAware::record(1,2,9),ZeroAware::record(1,4,11),ZeroAware::record(2,8,130)};
    std::sort(synthetic.records.begin(),synthetic.records.end());synthetic.index(small_base.size());
    auto encoded=synthetic;encoded.enable_direct(small_base);
    for(unsigned rank=0;rank<small_base.size();++rank)for(int z=0;z<25;++z)
        if(encoded.lookup(rank,z,small_base[rank])!=synthetic.lookup(rank,z,small_base[rank]))throw std::logic_error("direct encoding mismatch");
    std::cout<<"zero-aware PASS: "<<checked<<" abstract states, "<<extra.records.size()<<" overrides, "<<stronger<<" stronger values\n";
}
}
