#include "rank_keep.hpp"
#include <algorithm>
#include <iostream>
#include <random>
#include <chrono>
#include <string>
using p24::RankKeep;
int main(int argc,char** argv){size_t n=argc>1?std::stoull(argv[1]):2000000;std::mt19937 rng(241208);std::vector<uint32_t> parent(n),reference(n,UINT32_MAX);std::vector<uint8_t> live(n);parent[0]=UINT32_MAX;for(size_t i=1;i<n;++i){parent[i]=rng()%i;live[i]=rng()%17==0;}
 auto t=std::chrono::steady_clock::now();RankKeep keep(n);for(size_t i=n;i-->0;){if(live[i])keep.mark(i);if(keep.has(i)&&i)keep.mark(parent[i]);}auto count=keep.seal();auto sec=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();
 for(size_t i=n;i-->0;)if(live[i]||reference[i]!=UINT32_MAX){reference[i]=0;if(i)reference[parent[i]]=0;}
 uint32_t k=0;for(size_t i=0;i<n;++i)if(reference[i]!=UINT32_MAX)reference[i]=k++;
 if(k!=count)throw std::logic_error("count");
 uint64_t checks=0;for(size_t i=0;i<n;++i){if(keep.has(i)!=(reference[i]!=UINT32_MAX))throw std::logic_error("mark");if(keep.has(i)){if(keep.rank(i)!=reference[i]||(i&&keep.rank(parent[i])>=keep.rank(i)))throw std::logic_error("rank");++checks;}}
 std::cout<<"records,kept,rank_checks,rank_bytes,map_bytes,mark_seal_seconds\n"<<n<<','<<count<<','<<checks<<','<<keep.bytes()<<','<<n*4<<','<<sec<<'\n';}
