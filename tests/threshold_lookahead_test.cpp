#include "bounded_lookahead.hpp"
#include "threshold_lookahead.hpp"
#include <iostream>
#include <numeric>
#include <random>
#include <unordered_map>
#include <vector>
using B=std::array<int,25>;
int lc(const B& b){int h=0;for(int p=0;p<25;++p)if(b[p]!=24)h+=std::abs(p/5-b[p]/5)+std::abs(p%5-b[p]%5);for(int a=0;a<2;++a)for(int r=0;r<5;++r){int l[5],k=0,n=0;for(int c=0;c<5;++c){int t=b[a?c*5+r:r*5+c];if(t==24||(a?t%5:t/5)!=r)continue;int x=a?t/5:t%5;auto i=std::lower_bound(l,l+k,x);if(i==l+k)++k;*i=x;++n;}h+=2*(n-k);}return h;}
std::string key(B b){std::string s;for(int x:b)s+=char(x);return s;}
int main(){B goal{};std::iota(goal.begin(),goal.end(),0);std::vector<std::pair<B,int>> q{{goal,0}};std::unordered_map<std::string,int> seen{{key(goal),0}};for(size_t i=0;i<q.size();++i){auto [b,d]=q[i];if(d==12)continue;int z=std::find(b.begin(),b.end(),24)-b.begin();for(int p:{z-5,z+5,z-1,z+1})if(p>=0&&p<25&&std::abs(p/5-z/5)+std::abs(p%5-z%5)==1){auto c=b;std::swap(c[z],c[p]);if(seen.emplace(key(c),d+1).second)q.emplace_back(c,d+1);}}if(q.size()!=42272)throw std::logic_error("coverage");std::mt19937 rng(241208);std::vector<std::pair<B,int>> u;for(int i=0;i<10000;++i){B b=goal;std::shuffle(b.begin(),b.end(),rng);int inv=0;for(int j=0;j<25;++j)for(int k=j+1;k<25;++k)if(b[j]!=24&&b[k]!=24&&b[j]>b[k])++inv;if(inv&1)std::swap(*std::find(b.begin(),b.end(),0),*std::find(b.begin(),b.end(),1));u.emplace_back(b,-1);}std::cout<<"cohort,n,depth,gap,proved,full_calls,threshold_calls\n";
for(auto [name,cases]:{std::pair{"exact12",&q},std::pair{"uniform10000",&u}}){
 for(int depth:{2,4})for(int gap:{2,4}){uint64_t full=0,shortcalls=0,proved=0;auto f=lc;
  for(auto [b,d]:*cases){auto original=b;int z=std::find(b.begin(),b.end(),24)-b.begin(),h=lc(b);auto a=p24look::bounds(b,z,-1,depth,f,full);bool v=p24look::threshold(b,z,-1,depth,h+gap,h,f,shortcalls);if(b!=original||v!=(a[depth]>=h+gap)||(v&&d>=0&&h+gap>d))throw std::logic_error("threshold mismatch");proved+=v;}
  std::cout<<name<<','<<cases->size()<<','<<depth<<','<<gap<<','<<proved<<','<<full<<','<<shortcalls<<'\n';
 }
}}
