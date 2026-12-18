#include "search.hpp"
#include "edge_exhaustion.hpp"
#include "root_bounded_dfs.hpp"
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>
#include <sched.h>
#include <iomanip>
using namespace p24;
void audit(const Heuristic& h){
    using D=RootBoundedDFS;
    D(goal(),h,16).audit_walk(50000);
    std::vector<Board> q{goal()};std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    int tests=0;
    for(size_t i=0;i<q.size();++i){
        auto b=q[i];int d=seen.at(pack(b)),z=blank(b);
        if(i%13==0){
            D a(b,h,i%2?1:256);auto end=Clock::now()+std::chrono::seconds(1);
            if(a.run(d,end,0)!=D::Status::deadline)throw std::logic_error("deadline");
            if(d>=2&&a.run(d-2,end)!=D::Status::exhausted)throw std::logic_error("false shorter path");
            if(a.run(d,end)!=D::Status::found||a.path().size()!=size_t(d))throw std::logic_error("BFS");
            ++tests;
        }
        if(d==12)continue;
        for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;auto c=b;std::swap(c[z],c[p]);
        if(seen.emplace(pack(c),d+1).second)q.push_back(c);}
    }
    std::cerr<<"PASS 50000 PDB walk steps, "<<tests<<" BFS samples of "<<q.size()<<" states\n";
}
template<class D> void test(const Board& b,const Heuristic& h,int id,const std::string& mode,int bound,double budget){
    auto start=Clock::now(),end=start+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(budget));
    D d(b,h,1u<<23);
    auto r=d.run(bound,end);double sec=std::chrono::duration<double>(Clock::now()-start).count();
    std::ofstream f("results/root_"+std::to_string(id)+"_"+mode+"_"+std::to_string(bound)+".csv");
    f<<"case,mode,bound,status,seconds,nodes,eval,hits,path\n"<<id<<','<<mode<<','<<bound<<','<<
       (r==D::Status::found?"found":r==D::Status::deadline?"timeout":"exhausted")<<','<<std::setprecision(10)<<sec<<','<<d.expanded()<<','<<d.evaluations()<<','<<d.hits()<<','<<d.path()<<'\n';
}
int main(int argc,char** argv){
    Heuristic h;h.pdbs.emplace_back("6666","db",true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    audit(h);if(argc<3)return 0;
    std::ifstream f("benchmarks/hard_seeded.txt");std::string line;
    std::unordered_map<int,Board> boards;std::unordered_map<int,int> lengths;
    while(std::getline(f,line)){std::istringstream s(line);int i,ref,t;Board b{};std::string path;s>>i>>ref;for(auto& v:b){s>>t;v=t;}s>>path;if(!replay(b,path))return 2;boards[i]=b;lengths[i]=path.size();}
    for(int k=2;k<argc;k++){
        std::string arg=argv[k];int id=std::stoi(arg);auto m=arg.substr(arg.find(':')+1);
        int bound=lengths.at(id)-2;if(m.ends_with("4"))bound-=2;
        auto pid=fork();if(pid<0)return 2;if(!pid){
            cpu_set_t s;CPU_ZERO(&s);CPU_SET(k-2,&s);sched_setaffinity(0,sizeof(s),&s);
            if(m.starts_with("root"))test<RootBoundedDFS>(boards.at(id),h,id,m,bound,std::stod(argv[1]));
            else test<EdgeExhaustionDFS>(boards.at(id),h,id,m,bound,std::stod(argv[1]));
            _exit(0);
        }
    }
    int bad=0;for(int i=2;i<argc;i++){int status=0;if(wait(&status)<0||status)bad=1;}return bad;
}
