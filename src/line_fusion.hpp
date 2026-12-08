#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>
namespace p24fusion {
struct Cover {uint32_t tiles=0,patterns=0;};
inline std::vector<Cover> covers(const std::vector<uint32_t>& masks){
 if(masks.empty()||masks.size()>16)throw std::invalid_argument("pattern count");
 std::vector<Cover> out;for(uint32_t s=0;s<(1u<<masks.size());++s){uint32_t used=0;bool ok=true;for(size_t i=0;i<masks.size();++i)if(s>>i&1){if(used&masks[i]){ok=false;break;}used|=masks[i];}if(ok)out.push_back({used,s});}return out;
}
template<int W,class Board> struct Lines {
 std::array<std::array<int,W>,2*W> tiles{};std::array<int,2*W> sizes{};
 explicit Lines(const Board& b){for(int a=0;a<2;++a)for(int l=0;l<W;++l)for(int j=0;j<W;++j){int t=b[a?j*W+l:l*W+j];if(t==W*W-1||(a?t%W:t/W)!=l)continue;int i=a*W+l;tiles[i][sizes[i]++]=t;}}
 int residual(uint32_t used)const{int sum=0;for(int i=0;i<2*W;++i){int lis[W],n=0,k=0;for(int j=0;j<sizes[i];++j){int t=tiles[i][j];if(used>>t&1)continue;int v=i<W?t%W:t/W;auto p=std::lower_bound(lis,lis+k,v);if(p==lis+k)++k;*p=v;++n;}sum+=2*(n-k);}return sum;}
};
template<int W,class Board> std::array<int,3> evaluate(const Board& b,int md,const std::vector<Cover>& c,const std::vector<int>& values){
 Lines<W,Board> lines(b);int lc=lines.residual(0),dynamic=0,fused=lc;
 for(auto a:c){int sum=0;for(size_t i=0;i<values.size();++i)if(a.patterns>>i&1)sum+=values[i];dynamic=std::max(dynamic,sum);fused=std::max(fused,sum+lines.residual(a.tiles));}
 return {md+lc,md+std::max(dynamic,lc),md+fused};
}
}
