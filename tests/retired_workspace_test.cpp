#include "search.hpp"
#include <random>
#include <iostream>
using namespace p24;
// Independent exhaustive depth-bound DFS, no solver PDB, index or pruning
// other than Manhattan distance and immediate inverse elimination.
bool exists(Board& b,int z,int prev,int left){int h=manhattan(b);if(h>left)return false;if(b==goal())return true;if(!left)return false;for(int k=0;k<4;++k){int q=neighbor(z,k);if(q<0||q==prev)continue;std::swap(b[z],b[q]);bool ok=exists(b,q,z,left-1);std::swap(b[z],b[q]);if(ok)return true;}return false;}
int exact(Board b,int walk){for(int d=manhattan(b);d<=walk;d+=2)if(exists(b,blank(b),-1,d))return d;throw std::logic_error("oracle failed");}
int main(){std::mt19937 rng(241208);Heuristic h;h.fast_lines=true;uint64_t calls=0,solved=0,known=0,certified=0,reclaims=0,hits=0,writes=0,aborts=0;
 for(int i=0;i<320;++i){
  auto b=goal();int z=24,prev=-1,walk=i<64?12+i%13:16+i%53;for(int k=0;k<walk;++k){std::vector<int> moves;for(int m=0;m<4;++m){int q=neighbor(z,m);if(q>=0&&q!=prev)moves.push_back(q);}int q=moves[rng()%moves.size()];std::swap(b[z],b[q]);prev=z;z=q;}
  int d=i<64?exact(b,walk):-1;known+=d>=0;
  size_t cap=i<64?64+(i%3)*64:i%2?2000:10000;
  AnytimeWorkspaceImpl<true> c(b,h,cap,true,true,i%4,nullptr,true,true,true,false,nullptr,nullptr,-1,0,nullptr,0,0,true,2,0,12);
  Result y;y.branch_profile=true;
  for(double w:{4.0,1.7,1.0,1.0,1.0,1.0,1.0,1.0}){
   c.reweight(w);auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(30);
   auto s=c.advance(deadline,y);++calls;
   int u=y.found?int(y.path.size()):INT_MAX,lb=c.lower(u);
   if(s==AnytimeWorkspaceImpl<true>::Stop::deadline||!y.branches[0].valid()||!y.branches[1].valid()||y.expanded!=y.branches[0].expanded+y.branches[1].expanded)throw std::logic_error("retired accounting");
   if(y.found&&(!replay(b,y.path)||lb>u))throw std::logic_error("retired path");
   if(d>=0&&((lb!=INT_MAX&&lb>d)||u<d||(s==AnytimeWorkspaceImpl<true>::Stop::exhausted&&(!y.found||u!=d))))throw std::logic_error("retired exact oracle");
   if(s==AnytimeWorkspaceImpl<true>::Stop::exhausted){certified+=y.found;break;}
   if(s==AnytimeWorkspaceImpl<true>::Stop::capacity){
    if(!y.found)break;auto before=c.retired_write_count();
    if(c.reclaim_ranked(u,20,std::chrono::steady_clock::now()-std::chrono::seconds(1))||c.retired_write_count()!=before)throw std::logic_error("abort mutated retired cache");
    ++aborts;
    if(!c.reclaim_ranked(u,20,deadline))break;++reclaims;
   }
  }solved+=y.found;hits+=y.retired_hits;writes+=c.retired_write_count();
 }
 if(!reclaims||!writes||!solved||known!=64||!aborts)throw std::logic_error("retired coverage");
 std::cout<<"PASS boards=320 oracle="<<known<<" calls="<<calls<<" solved="<<solved<<" certified="<<certified<<" reclaims="<<reclaims<<" hits="<<hits<<" writes="<<writes<<" aborts="<<aborts<<'\n';
}
