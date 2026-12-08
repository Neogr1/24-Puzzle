#include "search.hpp"
#include <chrono>
#include <iostream>
#include <random>
using namespace p24;
static bool equal(const BranchCounts& a,const BranchCounts& b){return a.expanded==b.expanded&&a.legal==b.legal&&a.inverse==b.inverse&&a.duplicate==b.duplicate&&a.bound==b.bound&&a.fresh==b.fresh&&a.better==b.better;}
int main(){std::mt19937 rng(241208);Heuristic h;h.fast_lines=true;uint64_t expanded=0,comparisons=0,solved=0,capped=0;
 for(int i=0;i<128;++i){
  auto b=goal();int z=24,prev=-1;for(int k=0;k<8+i%65;++k){std::vector<int> moves;for(int m=0;m<4;++m){int q=neighbor(z,m);if(q>=0&&q!=prev)moves.push_back(q);}int q=moves[rng()%moves.size()];std::swap(b[z],b[q]);prev=z;z=q;}
  auto cap=i%3?2000:20000;
  AnytimeWorkspaceImpl<false> a(b,h,cap,true,true,i%4,nullptr,true,true,true);
  AnytimeWorkspaceImpl<true> c(b,h,cap,true,true,i%4,nullptr,true,true,true);
  AnytimeWorkspaceImpl<true> tagged(b,h,cap,true,true,i%4,nullptr,true,true,true,false,nullptr,nullptr,-1,0,nullptr,0,0,true,1);
  AnytimeWorkspaceImpl<true> dense(b,h,cap,true,true,i%4,nullptr,true,true,true,false,nullptr,nullptr,-1,0,nullptr,0,0,true,2);
  Result x,y,p,q;x.branch_profile=y.branch_profile=p.branch_profile=q.branch_profile=true;
  for(double w:{2.2,1.5,1.0,1.0}){
   a.reweight(w);c.reweight(w);tagged.reweight(w);dense.reweight(w);
   auto s=a.advance(std::chrono::steady_clock::now()+std::chrono::seconds(30),x);
   auto t=c.advance(std::chrono::steady_clock::now()+std::chrono::seconds(30),y);
   if(int(s)!=int(t)||s==AnytimeWorkspaceImpl<false>::Stop::deadline||x.path!=y.path||x.found!=y.found||x.expanded!=y.expanded||x.peak_nodes!=y.peak_nodes||a.lower(x.found?int(x.path.size()):INT_MAX)!=c.lower(y.found?int(y.path.size()):INT_MAX)||!equal(x.branches[0],y.branches[0])||!equal(x.branches[1],y.branches[1])||!x.branches[0].valid()||!x.branches[1].valid())throw std::logic_error("packed workspace mismatch");
   auto check_index=[&](auto& ws,Result& v){auto status=ws.advance(std::chrono::steady_clock::now()+std::chrono::seconds(30),v);if(int(status)!=int(s)||v.path!=x.path||v.found!=x.found||v.expanded!=x.expanded||v.peak_nodes!=x.peak_nodes||ws.lower(v.found?int(v.path.size()):INT_MAX)!=a.lower(x.found?int(x.path.size()):INT_MAX)||!equal(x.branches[0],v.branches[0])||!equal(x.branches[1],v.branches[1]))throw std::logic_error("packed index workspace mismatch");};
   check_index(tagged,p);check_index(dense,q);
   ++comparisons;
   if(s==AnytimeWorkspaceImpl<false>::Stop::capacity){++capped;break;}
   if(s==AnytimeWorkspaceImpl<false>::Stop::exhausted)break;
  }if(x.found){if(!replay(b,x.path))throw std::logic_error("packed replay");++solved;}expanded+=x.expanded;
 }
 if(!solved||!capped)throw std::logic_error("test coverage");
 std::cout<<"PASS boards=128 comparisons="<<comparisons<<" expansions="<<expanded<<" solved="<<solved<<" capacity="<<capped<<'\n';
}
