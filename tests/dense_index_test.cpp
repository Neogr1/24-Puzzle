#include "dense_index.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>
#include <array>
#include <string>
using D=p24::DenseIndex32;
struct K{uint64_t a,b;bool operator==(const K&)const=default;};
uint64_t hash(K k){auto mix=[](uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);};return mix(k.a)^mix(k.b);}
struct Table{int mode;std::vector<uint32_t> v;const std::vector<K>&keys;uint64_t probes=0,checks=0;Table(int m,size_t cap,const std::vector<K>&k):mode(m),keys(k){size_t n=D::slots(cap);if(mode!=2){size_t p=1;while(p<n)p*=2;n=p;}v.assign(n,D::none);}size_t slot(K k,uint64_t h){size_t i=mode==2?D::home(h,v.size()):h&(v.size()-1);while(true){++probes;auto x=v[i];if(x==D::none)return i;if(!mode||D::match(x,h)){++checks;if(keys[mode?D::decode(x):x]==k)return i;}i=mode==2?D::next(i,v.size()):(i+1)&(v.size()-1);}}uint32_t lookup(K k,uint64_t h){auto x=v[slot(k,h)];return mode?D::decode(x):x;}void put(uint32_t id,uint64_t h){v[slot(keys[id],h)]=mode?D::encode(id,h):id;}};
int main(int argc,char**argv){size_t n=argc>1?std::stoull(argv[1]):2000000;if(n<5||n>32000000)return 2;std::mt19937_64 rng(241208);std::vector<K> keys;keys.reserve(n);for(size_t i=0;i<n;++i)keys.push_back({i,rng()});std::vector<uint32_t> order(n);for(size_t i=0;i<n;++i)order[i]=i;std::shuffle(order.begin(),order.end(),rng);std::cout<<"mode,slots,entries,insert_seconds,lookup_seconds,probes,key_checks,checksum\n";for(int m=0;m<3;++m){Table t(m,n,keys);auto begin=std::chrono::steady_clock::now();for(uint32_t i:order)t.put(i,hash(keys[i]));auto mid=std::chrono::steady_clock::now();uint64_t sum=0;for(uint32_t i:order){auto h=hash(keys[i]);if(t.lookup(keys[i],h)!=i)throw std::logic_error("hit");if(t.lookup({keys[i].a+n,keys[i].b},hash({keys[i].a+n,keys[i].b}))!=D::none)throw std::logic_error("miss");sum+=i;}auto end=std::chrono::steady_clock::now();std::cout<<m<<','<<t.v.size()<<','<<n<<','<<std::chrono::duration<double>(mid-begin).count()<<','<<std::chrono::duration<double>(end-mid).count()<<','<<t.probes<<','<<t.checks<<','<<sum<<'\n';}std::vector<K> a{{1,2},{3,4},{5,6}};Table t(2,5,a);uint64_t h=UINT64_MAX;for(uint32_t i=0;i<3;++i)t.put(i,h);for(uint32_t i=0;i<3;++i)if(t.lookup(a[i],h)!=i)throw std::logic_error("collision");if(t.lookup({7,8},h)!=D::none)throw std::logic_error("wrap miss");if(D::encode(31999999,h)==D::none||D::decode(D::encode(31999999,h))!=31999999)throw std::logic_error("sentinel");std::cerr<<"PASS forced collision wrap and sentinel\n";}
