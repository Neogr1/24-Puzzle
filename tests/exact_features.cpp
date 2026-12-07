#include "pdb.hpp"
#include <fstream>
#include <sstream>
#include <unordered_set>
using namespace p24;
int main(int argc,char** argv){try{
    if(argc!=3)throw std::invalid_argument("usage: exact_features PDB_ROOT LABEL_CSV");
    Pdb pdb("6666",argv[1],true,true,true);
    std::ifstream in(argv[2]);std::string line;
    if(!std::getline(in,line)||line.find("distance,t0,t1")!=0)throw std::runtime_error("invalid label header");
    std::cout<<"distance";for(int i=0;i<25;++i)std::cout<<",t"<<i;
    std::cout<<",md,lc,h,pdb_min,pdb_max,pdb_spread,res_min,res_max,res_sum,res_nonzero,misplaced,blank_dist\n";
    std::unordered_set<Key,Hash> seen;
    while(std::getline(in,line)){if(line.empty())continue;std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);
        int d;Board b{},pos{},tr{};if(!(row>>d)||d<0)throw std::runtime_error("bad distance");
        int misplaced=0;for(int i=0;i<25;++i){int x;if(!(row>>x)||x<0||x>=25)throw std::runtime_error("bad tile");b[i]=x;pos[x]=i;tr[transpose(x)]=transpose(i);misplaced+=x!=i&&x!=BLANK;}
        std::string extra;if(row>>extra||!solvable(b)||!seen.insert(pack(b)).second)throw std::runtime_error("invalid or duplicate board");
        int m=manhattan(b),lc=line_conflict(b);std::array<int,2> sums{};int mn=1000,mx=0,sum=0,nz=0;
        for(int s=0;s<2;++s){const auto& ps=s?tr:pos;for(size_t g=0;g<pdb.groups.size();++g){
            U64 id=0;int mdg=0;for(int t:pdb.groups[g]){id=(id<<5)|ps[t];mdg+=md(t,ps[t]);}
            int v=pdb.lookup(g,id,mdg,ps[BLANK]),res=v-mdg;if(res<0||(res&1))throw std::logic_error("bad group residual");
            sums[s]+=v;mn=std::min(mn,res);mx=std::max(mx,res);sum+=res;nz+=res!=0;
        }}
        int h=std::max({lc,sums[0],sums[1]});
        if(h>d||((d-h)&1))throw std::logic_error("label violates admissible bound/parity");
        if(sums[0]!=pdb.eval(pos)||sums[1]!=pdb.eval(tr))throw std::logic_error("feature/full lookup mismatch");
        std::cout<<d;for(int x:b)std::cout<<','<<x;
        std::cout<<','<<m<<','<<lc<<','<<h<<','<<std::min(sums[0],sums[1])<<','<<std::max(sums[0],sums[1])<<','<<std::abs(sums[0]-sums[1])<<','<<mn<<','<<mx<<','<<sum<<','<<nz<<','<<misplaced<<','<<md(pos[BLANK],BLANK)<<'\n';
    }
    if(!in.eof()||seen.empty())throw std::runtime_error("label input failed");
    std::cerr<<"PASS features="<<seen.size()<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
