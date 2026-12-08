#include "retired_g.hpp"
#include <array>
#include <iostream>
#include <random>
#include <unordered_map>
#include <chrono>
struct Key {uint64_t lo=0,hi=0;bool operator==(const Key&)const=default;};
struct Hash {size_t operator()(Key k)const{auto x=k.lo^k.hi;x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}};
int main(){using Clock=std::chrono::steady_clock;auto start=Clock::now();std::mt19937_64 rng(241209);std::vector<Key> keys;for(int i=0;i<100000;++i)keys.push_back({uint64_t(i),rng()});p24::RetiredG<Key,Hash> c(16);std::unordered_map<Key,uint32_t,Hash> ref;uint64_t queries=0,hits=0,writes=0,replaces=0;for(int i=0;i<2000000;++i){auto k=keys[rng()%keys.size()];uint32_t g=rng()%300;auto s=c.remember(k,g);writes+=s!=0;replaces+=s==2;auto [p,newkey]=ref.emplace(k,g);if(!newkey)p->second=std::min(p->second,g);auto v=c.get(k);if(v==UINT32_MAX||v< p->second||v>g)throw std::logic_error("remember invariant");auto q=keys[rng()%keys.size()];auto j=c.get(q);if(j!=UINT32_MAX){auto it=ref.find(q);if(it==ref.end()||j<it->second)throw std::logic_error("false/lower hit");++hits;}++queries;Key miss{uint64_t(i)+100000,rng()};if(c.get(miss)!=UINT32_MAX)throw std::logic_error("false miss hit");++queries;}p24::RetiredG<Key,Hash> off; if(off.get(keys[0])!=UINT32_MAX||off.remember(keys[0],1)||off.bytes())throw std::logic_error("off");std::cout<<"operations,queries,hits,writes,replacements,bytes,seconds\n2000000,"<<queries<<','<<hits<<','<<writes<<','<<replaces<<','<<c.bytes()<<','<<std::chrono::duration<double>(Clock::now()-start).count()<<'\n';}
