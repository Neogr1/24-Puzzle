#include "search.hpp"
#include <random>
#include <iostream>
using namespace p24;
int main(){
 std::mt19937 rng(241208);Heuristic h;h.fast_lines=true;uint64_t checks=0,success=0,freed_total=0,solved=0,aborted=0;
 for(int i=0;i<256;++i){
  auto b=goal();int z=24,prev=-1;for(int k=0;k<16+i%53;++k){std::vector<int> moves;for(int m=0;m<4;++m){int q=neighbor(z,m);if(q>=0&&q!=prev)moves.push_back(q);}int q=moves[rng()%moves.size()];std::swap(b[z],b[q]);prev=z;z=q;}
  size_t cap=i%2?2000:10000;
  AnytimeWorkspaceImpl<true> a(b,h,cap,true,true,i%4,nullptr,true,true,true,false,nullptr,nullptr,-1,0,nullptr,0,0,true,2);
  AnytimeWorkspaceImpl<true,true> c(b,h,cap,true,true,i%4,nullptr,true,true,true,false,nullptr,nullptr,-1,0,nullptr,0,0,true,2);
  Result x,y;x.branch_profile=y.branch_profile=true;
  for(double w:{4.0,1.7,1.0,1.0,1.0,1.0}){
   a.reweight(w);c.reweight(w);
   auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(30);
   auto s=a.advance(deadline,x);auto t=c.advance(deadline,y);
   int u=x.found?int(x.path.size()):INT_MAX;
   if(int(s)!=int(t)||s==AnytimeWorkspaceImpl<true>::Stop::deadline||x.path!=y.path||x.found!=y.found||x.expanded!=y.expanded||x.peak_nodes!=y.peak_nodes||a.lower(u)!=c.lower(u))throw std::logic_error("reclaim workspace mismatch");
   for(int phase=0;phase<2;++phase){const auto& p=x.branches[phase];const auto& q=y.branches[phase];if(!p.valid()||!q.valid()||p.expanded!=q.expanded||p.legal!=q.legal||p.inverse!=q.inverse||p.duplicate!=q.duplicate||p.bound!=q.bound||p.fresh!=q.fresh||p.better!=q.better)throw std::logic_error("branch mismatch");}
   ++checks;
   if(x.found&&!replay(b,x.path))throw std::logic_error("path");
   if(s==AnytimeWorkspaceImpl<true>::Stop::exhausted)break;
   if(s==AnytimeWorkspaceImpl<true>::Stop::capacity){
    if(!x.found)break;
    auto before=c.lower(u);
    if(c.reclaim_ranked(u,20,std::chrono::steady_clock::now()-std::chrono::seconds(1),true)||c.lower(u)!=before)throw std::logic_error("abort mutation");
    ++aborted;
    auto f=a.reclaim_ranked(u,20,deadline,true),g=c.reclaim_ranked(u,20,deadline,true);
    if(f!=g||a.lower(u)!=c.lower(u))throw std::logic_error("rank reclaim mismatch");
    if(!f)break;
    ++success;freed_total+=f;
   }
  }solved+=x.found;
 }
 if(!success||!aborted||!solved)throw std::logic_error("reclaim coverage");
 std::cout<<"PASS boards=256 checks="<<checks<<" successful_reclaims="<<success<<" reclaimed="<<freed_total<<" aborts="<<aborted<<" solved="<<solved<<'\n';
}
