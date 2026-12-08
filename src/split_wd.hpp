#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <deque>
#include <numeric>
#include <stdexcept>
#include <vector>
namespace splitwd {
using B=std::array<int,25>;using Clock=std::chrono::steady_clock;
struct Class {
 std::vector<std::array<int,5>> counts;std::array<int,7776> ids{};std::vector<std::array<int,8>> moves;
 static int code(const std::array<int,5>& a){int k=0;for(int i=4;i>=0;--i)k=k*6+a[i];return k;}
 explicit Class(int n){ids.fill(-1);for(int i=0;i<7776;++i){int k=i,s=0;std::array<int,5>a{};for(auto& v:a){v=k%6;k/=6;s+=v;}if(s==n){ids[i]=counts.size();counts.push_back(a);}}
 for(auto a:counts){std::array<int,8> m{};m.fill(-1);for(int p=0;p<5;++p)if(a[p])for(int d:{-1,1})if(p+d>=0&&p+d<5){auto c=a;--c[p];++c[p+d];m[2*std::min(p,p+d)+(d==1)]=ids[code(c)];}moves.push_back(m);}}
};
struct WD {
 uint32_t mask;bool horizontal;std::array<int,5> n{},stride{};std::vector<Class> cl;std::vector<uint8_t> dist;uint64_t reached=0;int diameter=0;double seconds=0;
 int axis(int p)const{return horizontal?p%5:p/5;}
 explicit WD(uint32_t m,bool h):mask(m),horizontal(h){auto t=Clock::now();for(int i=0;i<24;++i)if(mask>>i&1)++n[axis(i)];int64_t size=1;for(int c=0;c<5;++c){cl.emplace_back(n[c]);if(size>100000000)throw std::runtime_error("dense cap");stride[c]=size;size*=cl.back().counts.size();}if(size>100000000)throw std::runtime_error("dense cap");dist.assign(size_t(size)*5,255);B g{};std::iota(g.begin(),g.end(),0);auto root=key(g);dist[root]=0;std::deque<uint32_t> q{root};while(!q.empty()){
 uint32_t k=q.front();q.pop_front();if(dist[k]!=255&&(dist[k]&128))continue;int d=dist[k];if(d>=127)throw std::logic_error("distance overflow");dist[k]|=128;++reached;diameter=std::max(diameter,d);int z=k%5,idx=k/5;std::array<int,5> id{},sum{};for(int c=0;c<5;++c){id[c]=idx%cl[c].counts.size();idx/=cl[c].counts.size();for(int i=0;i<5;++i)sum[i]+=cl[c].counts[id[c]][i];}
 // Anonymous non-group tile transfers cost zero; tracked transfers cost one.
 for(int p:{z-1,z+1})if(p>=0&&p<5){auto relax=[&](uint32_t u,int cost){if(dist[u]!=255&&(dist[u]&128)){if(d+cost<(dist[u]&127))throw std::logic_error("settled distance decreased");return;}if(d+cost<dist[u]){dist[u]=d+cost;if(cost)q.push_back(u);else q.push_front(u);}};if(sum[p]<5)relax(k+p-z,0);for(int c=0;c<5;++c){int v=cl[c].moves[id[c]][2*std::min(z,p)+(z>p)];if(v>=0)relax(uint32_t(int64_t(k)+int64_t(v-id[c])*stride[c]*5+p-z),1);}}
 }seconds=std::chrono::duration<double>(Clock::now()-t).count();}
 uint32_t key(const B& b)const{std::array<std::array<int,5>,5>a{};int z=-1;for(int p=0;p<25;++p){int t=b[p];if(t==24)z=axis(p);else if(mask>>t&1)++a[axis(t)][axis(p)];}int k=0;for(int c=0;c<5;++c){int id=cl[c].ids[Class::code(a[c])];if(id<0)throw std::logic_error("bad composition");k+=id*stride[c];}return k*5+z;}
 int eval(const B& b)const{int v=dist[key(b)];if(v==255||!(v&128))throw std::logic_error("unreached projection");return v&127;}
};
inline uint32_t range(int lo,int hi){return ((1u<<hi)-1)^((1u<<lo)-1);}
inline int md(const B& b,bool h){int s=0;for(int i=0;i<25;++i)if(b[i]!=24)s+=std::abs((h?i%5:i/5)-(h?b[i]%5:b[i]/5));return s;}
inline int lc(const B& b){int s=md(b,false)+md(b,true);for(int a=0;a<2;++a)for(int r=0;r<5;++r){int l[5],k=0,n=0;for(int j=0;j<5;++j){int t=b[a?j*5+r:r*5+j];if(t==24||(a?t%5:t/5)!=r)continue;int x=a?t/5:t%5;auto p=std::lower_bound(l,l+k,x);if(p==l+k)++k;*p=x;++n;}s+=2*(n-k);}return s;}
inline B goal(){B b{};std::iota(b.begin(),b.end(),0);return b;}
}
