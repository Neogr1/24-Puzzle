#include "search.hpp"
#include <chrono>
#include <iostream>
#include <random>
using namespace p24;
int main(){std::mt19937 rng(241208);Heuristic h;h.fast_lines=true;uint64_t checks=0,solved=0,capped=0,potential_calls=0;
 for(int i=0;i<128;++i){
  auto b=goal();int z=24,prev=-1;for(int k=0;k<20+i%53;++k){std::vector<int> moves;for(int m=0;m<4;++m){int p=neighbor(z,m);if(p>=0&&p!=prev)moves.push_back(p);}int p=moves[rng()%moves.size()];std::swap(b[z],b[p]);prev=z;z=p;}
  size_t cap=i%3?2000:20000;
  AnytimeWorkspaceImpl<false> a(b,h,cap,true,true,i%4,nullptr,true,true,true);
  AnytimeWorkspaceImpl<true> c(b,h,cap,true,true,i%4,nullptr,true,true,true,false,nullptr,nullptr,-1,0,nullptr,0,0,true,2);
  Result x,y;x.branch_profile=y.branch_profile=true;
  for(int j=0;j<6;++j){
   int target=x.found&&j%2?int(x.path.size())-2:-1;double w=j==0?2.2:1.15;
   if(target>=0)++potential_calls;
   a.reweight(w,target);c.reweight(w,target);
   auto s=a.advance(std::chrono::steady_clock::now()+std::chrono::seconds(30),x);
   auto t=c.advance(std::chrono::steady_clock::now()+std::chrono::seconds(30),y);
   int u=x.found?int(x.path.size()):INT_MAX;
   if(int(s)!=int(t)||s==AnytimeWorkspaceImpl<false>::Stop::deadline||x.path!=y.path||x.found!=y.found||x.expanded!=y.expanded||x.peak_nodes!=y.peak_nodes||a.lower(u)!=c.lower(u)||a.lower(u)>u)throw std::logic_error("potential workspace mismatch");
   for(int phase=0;phase<2;++phase){auto p=x.branches[phase],q=y.branches[phase];if(!p.valid()||!q.valid()||p.expanded!=q.expanded||p.legal!=q.legal||p.inverse!=q.inverse||p.duplicate!=q.duplicate||p.bound!=q.bound||p.fresh!=q.fresh||p.better!=q.better)throw std::logic_error("potential branch mismatch");}
   if(x.found&&!replay(b,x.path))throw std::logic_error("potential replay");
   ++checks;
   if(s==AnytimeWorkspaceImpl<false>::Stop::capacity){++capped;break;}
   if(s==AnytimeWorkspaceImpl<false>::Stop::exhausted)break;
  }solved+=x.found;
 }
 if(!solved||!capped||!potential_calls)throw std::logic_error("potential test coverage");
 std::cout<<"PASS boards=128 checks="<<checks<<" solved="<<solved<<" capacity="<<capped<<" potential_calls="<<potential_calls<<'\n';
}
