#include "directional_distance.hpp"
#include "split_wd.hpp"
#include <iostream>
#include <sstream>
using splitwd::WD;
using p24::Board;
static splitwd::B ints(const Board& b){splitwd::B x{};std::copy(b.begin(),b.end(),x.begin());return x;}
struct PairWD{WD v,h;PairWD(uint32_t m):v(m,false),h(m,true){}int eval(const splitwd::B& b)const{return v.eval(b)+h.eval(b);}};
int main(int argc,char**argv){try{
 if(argc!=5)throw std::invalid_argument("usage: split_wd_pdb_audit DB WD_FILE KORF UNIFORM");
 p24::WalkingTable<5> full;full.load(argv[2]);
 p24::Pdb pdb("6666",argv[1],true,true,true);
 std::vector<PairWD> split12,split8,pairs;
 for(auto m:{splitwd::range(0,12),splitwd::range(12,24)})split12.emplace_back(m);
 for(auto m:{splitwd::range(0,8),splitwd::range(8,16),splitwd::range(16,24)})split8.emplace_back(m);
 std::array<std::array<int,4>,4> index{};std::array<uint32_t,4> masks{};
 for(int i=0;i<4;++i)for(int t:pdb.groups[i])masks[i]|=1u<<t;
 for(int i=0;i<4;++i)for(int j=i+1;j<4;++j){index[i][j]=index[j][i]=pairs.size();pairs.emplace_back(masks[i]|masks[j]);const auto& a=pairs.back();std::cerr<<"pair="<<i<<','<<j<<" slots="<<a.v.dist.size()+a.h.dist.size()<<" reached="<<a.v.reached+a.h.reached<<'\n';}
 auto calc=[&](const Board& b){auto x=ints(b);int wd=full.axis(b,0)+full.axis(b,1),s12=0,s8=0,base=p24::line_conflict(b),hybrid=base,pair_gain=0;
  for(auto& a:split12)s12+=a.eval(x);for(auto& a:split8)s8+=a.eval(x);
  if(s12>wd||s8>wd)throw std::logic_error("full WD dominance");
  Board tr{};for(int i=0;i<25;++i)tr[p24::transpose(i)]=p24::transpose(b[i]);
  for(auto& board:{b,tr}){auto y=ints(board);Board pos{};for(int i=0;i<25;++i)pos[board[i]]=i;std::array<int,4> p{};for(int i=0;i<4;++i){p24::U64 id=0;int md=0;for(int t:pdb.groups[i]){id=(id<<5)|pos[t];md+=p24::md(t,pos[t]);}p[i]=pdb.lookup(i,id,md,pos[24]);}
   int sum=std::accumulate(p.begin(),p.end(),0);if(sum!=pdb.eval(pos))throw std::logic_error("PDB feature mismatch");base=std::max(base,sum);std::array<int,6> value{};for(size_t i=0;i<pairs.size();++i)value[i]=pairs[i].eval(y);
   for(int j=1;j<4;++j){int k=j==1?2:1,l=6-j-k;int a=std::max(p[0]+p[j],value[index[0][j]]),c=std::max(p[k]+p[l],value[index[k][l]]);hybrid=std::max(hybrid,a+c);}
   for(int i=0;i<4;++i)for(int j=i+1;j<4;++j)pair_gain+=value[index[i][j]]>p[i]+p[j];
  }
  if(hybrid<base)throw std::logic_error("hybrid dominance");
  return std::array<int,7>{s12,s8,wd,base,std::max(base,wd),std::max(hybrid,wd),pair_gain};};
 std::cout<<"cohort,case,known_optimal,split12,split8,full_wd,pdb,max_pdb_wd,pair_hybrid,pair_local_gains\n";
 uint64_t states=0,edges=0;std::unordered_map<p24::Key,int,p24::Hash> seen;std::vector<std::pair<Board,int>> queue{{p24::goal(),0}};seen.emplace(p24::pack(queue[0].first),0);
 for(size_t i=0;i<queue.size();++i){auto [b,d]=queue[i];auto v=calc(b);if(v[5]>d)throw std::logic_error("hybrid bound violation");++states;int z=p24::blank(b);for(int m=0;m<4;++m){int p=p24::neighbor(z,m);if(p<0)continue;auto c=b;std::swap(c[z],c[p]);auto w=calc(c);if(std::abs(v[5]-w[5])>1)throw std::logic_error("hybrid consistency violation");++edges;if(d<12&&seen.emplace(p24::pack(c),d+1).second)queue.emplace_back(c,d+1);}}
 if(states!=42272||edges!=141084)throw std::logic_error("BFS coverage");std::cerr<<"PASS exact_states="<<states<<" edges="<<edges<<'\n';
 for(int i=3;i<5;++i){std::ifstream in(argv[i]);std::string line;int n=0;while(std::getline(in,line)){if(line.empty()||line[0]=='#')continue;std::istringstream row(line);int id,opt;Board b{};if(!(row>>id>>opt))throw std::logic_error("bad corpus");for(auto& t:b){int x;if(!(row>>x)||x<0||x>=25)throw std::logic_error("bad tile");t=x;}if(!p24::solvable(b))throw std::logic_error("bad board");auto v=calc(b);if(opt>=0&&v[5]>opt)throw std::logic_error("corpus bound violation");std::cout<<(i==3?"korf50":"own_uniform100")<<','<<id<<','<<opt;for(int x:v)std::cout<<','<<x;std::cout<<'\n';++n;}if(n!=(i==3?50:100))throw std::logic_error("corpus count");}
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
