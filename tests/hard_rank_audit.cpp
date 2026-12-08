#include "residual_order.hpp"
#include <fstream>
#include <sstream>
#include <cmath>
#include <iostream>
using namespace p24;
int main(int argc,char**argv){try{
 if(argc!=4)throw std::invalid_argument("usage: hard_rank_audit DB OLD_VAL NEW_VAL");
 Pdb pdb("6666",argv[1],true,true,false,0,true);
 uint64_t n=0;double sums[2]{};
 for(int file=2;file<4;++file){std::ifstream in(argv[file]);std::string line;
 if(!std::getline(in,line)||line.find("distance,t0,t1")!=0)throw std::logic_error("header");
 while(std::getline(in,line)){if(line.empty())continue;std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);
 int d;Board b{};if(!(row>>d)||d<0)throw std::logic_error("distance");for(int i=0;i<25;++i){int t;if(!(row>>t)||t<0||t>=25)throw std::logic_error("tile");b[i]=t;}
 std::array<double,12>x{};for(auto& v:x)if(!(row>>v)||!std::isfinite(v))throw std::logic_error("feature");
 std::string extra;if(row>>extra||!solvable(b)||x[2]>d)throw std::logic_error("row");
 double a=residual_order_score(pdb,b,int(x[2]),1),c=residual_order_score(pdb,b,int(x[2]),2);
 if(std::abs(a-hard_rank_full(x))>1e-10||std::abs(c-hard_rank_cheap(int(x[0]),int(x[1]),int(x[2]),int(x[10]),int(x[11])))>1e-10)throw std::logic_error("runtime rank mismatch");
 sums[0]+=a;sums[1]+=c;++n;
 }}if(n!=1923)throw std::logic_error("coverage");
 std::cout<<"PASS rows="<<n<<" full_checksum="<<sums[0]<<" cheap_checksum="<<sums[1]<<'\n';return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
