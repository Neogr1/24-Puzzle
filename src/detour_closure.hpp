#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <vector>
namespace p24detour {
// Two disjoint partitions of all numbered tiles. Demands are extra move pairs.
// For any fixed choice of row/column vertex covers, subtract its forced pairs,
// then solve the remaining bipartite covering problem via independent sets.
template<int W,int G> class Closure {
 static constexpr int T=W*W-1, N=2*G;
 std::array<uint32_t,N> masks{};
 std::array<std::array<int,2>,T> groups{};
 std::vector<unsigned> independent;
public:
 explicit Closure(const std::array<uint32_t,N>& m):masks(m){
  for(int s=0;s<2;++s){uint32_t used=0;for(int g=s*G;g<(s+1)*G;++g){if(!m[g]||(m[g]&used)||(m[g]>>T))throw std::invalid_argument("partition");used|=m[g];for(int t=0;t<T;++t)if(m[g]>>t&1)groups[t][s]=g;}if(used!=((1u<<T)-1))throw std::invalid_argument("partition coverage");}
  for(unsigned s=1;s<(1u<<N);++s){uint32_t used=0;bool ok=true;for(int g=0;g<N;++g)if(s>>g&1){if(used&m[g]){ok=false;break;}used|=m[g];}if(!ok)continue;
   bool maximal=true;for(int g=0;g<N;++g)if(!(s>>g&1)&&!(used&m[g])){maximal=false;break;}if(maximal)independent.push_back(s);}
 }
 struct Result {int pairs=0;uint64_t choices=0;};
 // Negative pairs means the audit skipped enumeration, not a lower bound.
 template<class Board> Result evaluate(const Board& b,const std::array<int,N>& demand,uint64_t limit=65536)const{
  std::array<std::vector<uint32_t>,2*W> options;int lines=0;uint64_t combinations=1;
  for(int a=0;a<2;++a)for(int l=0;l<W;++l){int tiles[W],n=0;for(int j=0;j<W;++j){int t=b[a?j*W+l:l*W+j];if(t==T||(a?t%W:t/W)!=l)continue;tiles[n++]=t;}
   unsigned adj[W]{};bool conflict=false;for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)if(tiles[i]>tiles[j]){adj[i]|=1u<<j;adj[j]|=1u<<i;conflict=true;}
   if(!conflict)continue;
   // Complement of every maximal independent set is a minimal vertex cover.
   auto& v=options[lines++];for(unsigned s=0;s<(1u<<n);++s){bool ok=true;for(int i=0;i<n;++i)if(!(s>>i&1)&&((adj[i]&~s)!=0)){ok=false;break;}if(!ok)continue;
    for(int i=0;i<n&&ok;++i)if((s>>i&1)&&!(adj[i]&~s))ok=false;
    if(ok){uint32_t t=0;for(int i=0;i<n;++i)if(s>>i&1)t|=1u<<tiles[i];v.push_back(t);}}
   if(v.empty())throw std::logic_error("cover enumeration");
   if(combinations>limit/v.size())return {-1,0};
   combinations*=v.size();
  }
  Result out{1000000,0};std::array<int,N> forced{};
  auto dfs=[&](auto&& self,int line,int cost)->void{
   if(line==lines){++out.choices;int extra=0;for(unsigned s:independent){int x=0;for(int g=0;g<N;++g)if(s>>g&1)x+=std::max(0,demand[g]-forced[g]);extra=std::max(extra,x);}out.pairs=std::min(out.pairs,cost+extra);return;}
   for(uint32_t m:options[line]){auto add=[&](int d){for(uint32_t x=m;x;x&=x-1){int t=std::countr_zero(x);for(int g:groups[t])forced[g]+=d;}};add(1);self(self,line+1,cost+std::popcount(m));add(-1);}
  };dfs(dfs,0,0);return out;
 }
};
}
