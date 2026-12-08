#include "grouped_open.hpp"
#include <chrono>
#include <iostream>
#include <random>
#include <tuple>
#include <queue>
#include <cmath>
using p24::GroupedOpen;
struct Node{uint32_t id,g;uint16_t h;};
struct Entry{double f;uint16_t h;uint32_t g,id;bool operator<(const Entry& b)const{return f!=b.f?f>b.f:h!=b.h?h>b.h:g!=b.g?g>b.g:id<b.id;}};
Entry entry(Node n,double w,int target){double f;if(target<0)f=n.g+w*n.h;else if(uint64_t(n.g)+n.h>uint64_t(target))f=INFINITY;else if(!n.h)f=0;else f=double(n.h)/(target-int(n.g));return {f,n.h,n.g,n.id};}
int main(){std::mt19937 rng(241208);GroupedOpen q;std::vector<Node> live;uint32_t next=0;uint64_t checks=0;double w=2.2;int target=-1;
 for(int stage=0;stage<80;++stage){w=1.+(rng()%150)/100.;target=stage%3?int(50+rng()%180):-1;q.reweight(w,target);for(int j=0;j<500;++j){Node n{next++,uint32_t(rng()%160),uint16_t(rng()%130)};q.push(n.id,n.g,n.h);live.push_back(n);}std::priority_queue<Entry> ref;for(auto n:live)ref.push(entry(n,w,target));unsigned pops=stage==79?live.size():rng()%800;std::vector<bool> dead(next);while(pops--&&!ref.empty()){if(q.empty()||q.top()!=ref.top().id)throw std::logic_error("ordering mismatch");dead[q.top()]=true;q.pop();ref.pop();++checks;}live.erase(std::remove_if(live.begin(),live.end(),[&](Node n){return dead[n.id];}),live.end());if(live.size()!=q.size())throw std::logic_error("size mismatch");}if(!q.empty())throw std::logic_error("not drained");
 std::vector<Node> data;data.reserve(1000000);for(uint32_t i=0;i<1000000;++i){Node n{i,uint32_t(rng()%160),uint16_t(rng()%130)};data.push_back(n);q.push(n.id,n.g,n.h);}std::vector<std::pair<double,int>> configs;for(int i=0;i<40;++i)configs.emplace_back(1.01+i*.017,i%2?100+i:-1);using Clock=std::chrono::steady_clock;std::vector<uint32_t> expect;auto start=Clock::now();for(auto [weight,bound]:configs){std::vector<Entry> a;a.reserve(data.size());for(auto n:data)a.push_back(entry(n,weight,bound));std::make_heap(a.begin(),a.end());expect.push_back(a.front().id);}auto full=std::chrono::duration<double>(Clock::now()-start).count();start=Clock::now();for(size_t i=0;i<configs.size();++i){q.reweight(configs[i].first,configs[i].second);if(q.top()!=expect[i])throw std::logic_error("reweight mismatch");}auto grouped=std::chrono::duration<double>(Clock::now()-start).count();std::cout<<"checks,records,buckets,reweights,full_seconds,grouped_seconds\n"<<checks<<','<<data.size()<<','<<q.buckets()<<','<<configs.size()<<','<<full<<','<<grouped<<'\n';}
