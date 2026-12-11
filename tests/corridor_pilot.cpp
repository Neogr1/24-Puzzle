// Multi-source incumbent-corridor pilot. Independent of the solver.
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
using Clock=std::chrono::steady_clock;
using Board=std::array<uint8_t,25>;
struct Hash { size_t operator()(Board const& b) const noexcept { uint64_t h=14695981039346656037ull; for(auto t:b) h=(h^t)*1099511628211ull; return size_t(h^(h>>32)); } };
constexpr char moves[]="LRUD";
int target(int z,int m) { switch(m){case 0:return z%5?z-1:-1;case 1:return z%5!=4?z+1:-1;case 2:return z>=5?z-5:-1;case 3:return z<20?z+5:-1;default:return -1;} }
int blank(Board const& b){return int(std::find(b.begin(),b.end(),24)-b.begin());}
Board goal(){ Board b{};for(int i=0;i<25;i++)b[i]=uint8_t(i);return b; }
void validate(Board b){std::sort(b.begin(),b.end());if(b!=goal())throw std::invalid_argument("invalid board");}
std::vector<Board> replay(Board b,std::string const& p){validate(b);std::vector<Board> out{b};int z=blank(b);for(char c:p){auto it=std::find(moves,moves+4,c);int t=target(z,int(it-moves));if(t<0)throw std::invalid_argument("illegal path");std::swap(b[z],b[t]);z=t;out.push_back(b);}return out;}
struct Node { Board b;uint8_t z,depth; };
struct Result { std::string path;size_t nodes=0,expanded=0;bool complete=false,timeout=false;double ms=0; };
Result corridor(Board start,std::string const& incumbent,int radius,size_t cap,int budget_ms){
 auto begin=Clock::now();auto end=begin+std::chrono::milliseconds(budget_ms);Result r;r.path=incumbent;
 auto spine=replay(start,incumbent);if(spine.back()!=goal())throw std::invalid_argument("incumbent not solved");
 if(radius<0||radius>20||cap<spine.size()||cap>=std::numeric_limits<uint32_t>::max()||budget_ms<=0)throw std::invalid_argument("invalid budget");
 std::vector<Node> nodes;nodes.reserve(cap);std::unordered_map<Board,uint32_t,Hash> ids;ids.reserve(cap);
 auto add=[&](Board const& b,int z,int d){auto [it,fresh]=ids.try_emplace(b,uint32_t(nodes.size()));if(fresh)nodes.push_back({b,uint8_t(z),uint8_t(d)});return it->second;};
 for(auto const& b:spine)add(b,blank(b),0);
 bool truncated=false;
 // Reserve half the deadline for graph search; a truncated graph still has the original path.
 auto build_end=begin+std::chrono::milliseconds(budget_ms/2);
 for(size_t i=0;i<nodes.size();i++){
  if(nodes[i].depth>=radius)break;
  if((i&63)==0&&Clock::now()>=build_end){truncated=true;break;}
  Node n=nodes[i];for(int m=0;m<4;m++){int t=target(n.z,m);if(t<0)continue;Board b=n.b;std::swap(b[n.z],b[t]);if(nodes.size()>=cap){truncated=true;break;}add(b,t,n.depth+1);}if(truncated)break;
 }
 r.nodes=nodes.size();r.complete=!truncated;
 const uint32_t none=std::numeric_limits<uint32_t>::max();std::vector<uint32_t> parent(nodes.size(),none),q;std::vector<char> how(nodes.size());q.reserve(nodes.size());auto source=ids.at(start),dest=ids.at(goal());q.push_back(source);parent[source]=source;
 for(size_t i=0;i<q.size()&&parent[dest]==none;i++){
  if((i&63)==0&&Clock::now()>=end){r.timeout=true;break;}
  auto id=q[i];Node n=nodes[id];r.expanded++;
  for(int m=0;m<4;m++){int t=target(n.z,m);if(t<0)continue;Board b=n.b;std::swap(b[n.z],b[t]);auto it=ids.find(b);if(it==ids.end())continue;auto j=it->second;if(parent[j]!=none)continue;parent[j]=id;how[j]=moves[m];q.push_back(j);}
 }
 if(parent[dest]!=none){std::string p;for(uint32_t j=dest;j!=source;j=parent[j])p+=how[j];std::reverse(p.begin(),p.end());if(p.size()<r.path.size())r.path=p;}
 if(replay(start,r.path).back()!=goal()||r.path.size()>incumbent.size())throw std::logic_error("invalid improvement");
 r.ms=std::chrono::duration<double,std::milli>(Clock::now()-begin).count();return r;
}
int main(int argc,char** argv){try{
 if(argc==2&&std::string(argv[1])=="--test"){
  auto b=goal();auto x=corridor(b,"LR",4,10000,100);if(!x.path.empty())throw std::logic_error("loop not removed");
  std::swap(b[23],b[24]);auto y=corridor(b,"RLR",3,10000,100);if(y.path!="R")throw std::logic_error("detour not removed");
  auto z=corridor(b,"R",1,10000,100);if(z.path!="R")throw std::logic_error("optimal changed");
  try{corridor(b,"D",1,10000,100);throw std::logic_error("illegal accepted");}catch(std::invalid_argument const&){}
  std::cout<<"PASS\n";return 0;
 }
 if(argc!=4)throw std::invalid_argument("usage: corridor_pilot radius node_cap budget_ms < input");
 int rad=std::stoi(argv[1]),ms=std::stoi(argv[3]);size_t cap=std::stoull(argv[2]);std::string id,path;int known;
 std::cout<<"case,known,old,new,nodes,expanded,complete,timeout,ms,path\n";
 while(std::cin>>id>>known){Board b{};for(auto& t:b){int v;if(!(std::cin>>v)||v<0||v>24)throw std::invalid_argument("bad input");t=uint8_t(v);}if(!(std::cin>>path))throw std::invalid_argument("missing path");auto r=corridor(b,path,rad,cap,ms);if(known>=0&&r.path.size()<size_t(known))throw std::logic_error("below reference");std::cout<<id<<','<<known<<','<<path.size()<<','<<r.path.size()<<','<<r.nodes<<','<<r.expanded<<','<<r.complete<<','<<r.timeout<<','<<r.ms<<','<<r.path<<'\n';}
 }catch(std::exception const& e){std::cerr<<e.what()<<'\n';return 1;}}
