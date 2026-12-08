#include "restart_bound.hpp"
#include <array>
#include <chrono>
#include <iostream>
#include <numeric>
#include <random>
#include <unordered_map>
using Key=uint64_t;using B=std::array<int,9>;
Key pack(B b){Key x=0;for(int i=0;i<9;++i)x|=Key(b[i])<<(4*i);return x;}
B unpack(Key k){B b{};for(int i=0;i<9;++i)b[i]=(k>>(4*i))&15;return b;}
int md(B b){int v=0;for(int i=0;i<9;++i)if(b[i]!=8)v+=std::abs(i/3-b[i]/3)+std::abs(i%3-b[i]%3);return v;}
std::vector<Key> neighbors(Key k){B b=unpack(k);int z=std::find(b.begin(),b.end(),8)-b.begin();std::vector<Key> a;for(int p:{z-3,z+3,z-1,z+1})if(p>=0&&p<9&&std::abs(p/3-z/3)+std::abs(p%3-z%3)==1){std::swap(b[z],b[p]);a.push_back(pack(b));std::swap(b[z],b[p]);}return a;}
struct Hash{size_t operator()(Key k)const{k^=k>>30;k*=0xbf58476d1ce4e5b9ULL;k^=k>>27;k*=0x94d049bb133111ebULL;return k^(k>>31);}};
int main(){B b{};std::iota(b.begin(),b.end(),0);Key goal=pack(b);std::vector<Key> q{goal};std::unordered_map<Key,int,Hash>d{{goal,0}};for(size_t i=0;i<q.size();++i)for(Key k:neighbors(q[i]))if(d.emplace(k,d.at(q[i])+1).second)q.push_back(k);if(q.size()!=181440)throw std::logic_error("coverage");p24::RestartBoundCache<Key,Hash> tiny(1);tiny.raise(1,4);if(tiny.get(1)!=4||tiny.raise(1,2))throw std::logic_error("monotonic");Key collision=2;while((Hash{}(collision)&1)!=(Hash{}(1)&1))++collision;tiny.raise(collision,6);if(tiny.get(1)||tiny.get(collision)!=6)throw std::logic_error("full key collision");
 std::mt19937 rng(241208);p24::RestartBoundCache<Key,Hash> cache(18);uint64_t updates=0,checks=0;std::cout<<"sweep,states,mean_h,gain_cases,max_gain,updates,checks\n";for(int sweep=0;sweep<=4;++sweep){if(sweep){std::shuffle(q.begin(),q.end(),rng);for(Key k:q)if(k!=goal){int old=std::max(md(unpack(k)),cache.get(k)),best=1000;for(Key c:neighbors(k)){int h=std::max(md(unpack(c)),cache.get(c));if(h>d.at(c))throw std::logic_error("child inadmissible");++checks;best=std::min(best,h+1);}if(best>old){if(best>d.at(k))throw std::logic_error("backup inadmissible");updates+=cache.raise(k,best);}}}uint64_t sum=0,gain=0;int mx=0;for(Key k:q){int m=md(unpack(k)),h=std::max(m,cache.get(k));if(h>d.at(k)||(h-m)%2)throw std::logic_error("lookup bound");sum+=h;gain+=h>m;mx=std::max(mx,h-m);++checks;}std::cout<<sweep<<','<<q.size()<<','<<double(sum)/q.size()<<','<<gain<<','<<mx<<','<<updates<<','<<checks<<'\n';}std::cerr<<"PASS cache_bytes="<<cache.bytes()<<'\n';}
