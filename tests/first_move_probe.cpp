#include "search.hpp"
#include "root_bounded_dfs.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <iomanip>
#include <sys/wait.h>
#include <unistd.h>
#include <sched.h>
using namespace p24;
// Independent suffix queries. Returning immediately to the start is allowed.
// A branch timeout is never a lower bound.
int main(int argc,char**argv){
 if(argc<5)return 1;
 Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
 cpu_set_t allowed;CPU_ZERO(&allowed);if(sched_getaffinity(0,sizeof(allowed),&allowed))return 1;
 std::vector<int> cores;for(int k=0;k<CPU_SETSIZE;k++)if(CPU_ISSET(k,&allowed))cores.push_back(k);
 std::ifstream in(argv[2]);std::string line;int tasks=0,matched=0;
 while(std::getline(in,line)){
  int id,ref,t;std::istringstream s(line);if(!(s>>id>>ref))return 1;
  bool use=false;for(int a=4;a<argc;a++)use|=std::stoi(argv[a])==id;
  if(!use)continue;
  matched++;
  Board b;for(auto& v:b){if(!(s>>t)||t<0||t>=25)return 1;v=t;}
  std::string seed;if(!(s>>seed)||!solvable(b)||!replay(b,seed))return 1;
  int target=int(seed.size())-2,z=blank(b);
  for(int m=0;m<4;m++){
   int q=neighbor(z,m);if(q<0)continue;
   int cpu=cores.at((tasks++)%cores.size());
   auto pid=fork();if(pid<0)return 1;
   if(!pid){
    cpu_set_t mask;CPU_ZERO(&mask);CPU_SET(cpu,&mask);if(sched_setaffinity(0,sizeof(mask),&mask))_exit(2);
    auto c=b;std::swap(c[z],c[q]);
    auto start=Clock::now();
    RootBoundedDFS d(c,h,1u<<23);
    auto r=d.run(target-1,start+std::chrono::seconds(std::stoi(argv[3])));
    double elapsed=std::chrono::duration<double>(Clock::now()-start).count();
    using S=RootBoundedDFS::Status;
    auto path=r==S::found?LABEL[m]+d.path():std::string();
    if(r==S::found&&(!replay(b,path)||int(path.size())>target||int(path.size())<ref))_exit(3);
    std::ostringstream o;
    o<<id<<','<<target<<','<<LABEL[m]<<','<<h(c)<<','<<cpu<<','<<(r==S::found?"found":r==S::deadline?"timeout":"exhausted")<<','<<std::fixed<<std::setprecision(6)<<elapsed<<','<<d.expanded()<<','<<path<<'\n';
    std::cout<<o.str()<<std::flush;_exit(0);
   }
  }
 }
 int bad=matched!=argc-4;for(int i=0;i<tasks;i++){int w;if(wait(&w)<0||w)bad=1;}return bad;
}
