#include "beam_expanded_tt.hpp"
#include <array>
#include <random>
#include <iostream>
#include <chrono>
struct Key{uint64_t lo=0,hi=0;bool operator==(const Key&)const=default;};
struct Hash{size_t operator()(Key x)const{return x.lo ^ (x.hi*0x9e3779b97f4a7c15ULL);}};
int main(){
    using namespace p24; BeamExpandedTT<Key,Hash> t(10); std::mt19937_64 r(241211);struct E{Key k;unsigned depth=0;bool valid=false;};std::array<E,1024> oracle{};
    auto begin=std::chrono::steady_clock::now();uint64_t hits=0,replacements=0;
    for(unsigned pass=0;pass<100;++pass){t.begin_pass();oracle={};for(unsigned i=0;i<20000;++i){Key k{r()%2048,r()%4};unsigned d=r()%180;auto& e=oracle[Hash{}(k)&1023];bool expect=e.valid&&e.k==k&&e.depth<=d;if(t.contains(k,d)!=expect)throw std::logic_error("hit mismatch");hits+=expect;bool replace=e.valid&&!(e.k==k);if(t.remember(k,d)!=replace)throw std::logic_error("replacement mismatch");replacements+=replace;if(!expect)e={k,d,true};if(!t.contains(k,d))throw std::logic_error("missing just-inserted key");}}
    BeamExpandedTT<Key,Hash> wrap(1);wrap.begin_pass();wrap.remember({0,0},0);for(unsigned i=0;i<65535;++i)wrap.begin_pass();if(wrap.contains({0,0},180))throw std::logic_error("epoch leaked");wrap.remember({0,0},1);if(wrap.contains({0,0},0)||!wrap.contains({0,0},1))throw std::logic_error("depth check");
    std::cout<<"PASS 2000000 probes + inserts + readbacks; hits="<<hits<<" replacements="<<replacements<<" cache bytes="<<t.bytes()<<" epoch wrap PASS elapsed="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count()<<"s\n";
}
