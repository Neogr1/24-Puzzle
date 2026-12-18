#include "search.hpp"
#include "root_bounded_dfs.hpp"
#include <unistd.h>
#include <sys/wait.h>
#include <sched.h>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <random>
using namespace p24;
using TrialSolver=RootBoundedDFS;
void audit(const Heuristic& h){
    std::mt19937 rng(241218);
    for(int i=0;i<120;i++){
        std::string witness;Board b=goal();int z=blank(b),prev=-1;
        for(int k=0;k<25+i%36;++k){
            int m,p;do{m=int(rng()%4);p=neighbor(z,m);}while(p<0||(prev>=0&&m==(prev^1)));
            witness=LABEL[m^1]+witness;std::swap(b[z],b[p]);z=p;prev=m;
        }
        int bound=h(b)+2*(i%4);
        BoundedPolisher ref(b,h,1u<<15);
        auto st=ref.run(bound,Clock::now()+std::chrono::seconds(3));
        if(st==BoundedPolisher::Status::deadline)throw std::logic_error("reference timeout");
        for(int m:{0,1,4,5}){
            TrialSolver d(b,h,256,m,witness);
            d.run(bound,Clock::now()+std::chrono::seconds(1),7);
            auto r=d.run(bound,Clock::now()+std::chrono::seconds(3));
            if(r==TrialSolver::Status::deadline||(r==TrialSolver::Status::found)!=(st==BoundedPolisher::Status::found))
                throw std::logic_error("reachability");
        }
    }
    std::cerr<<"480 reachability checks passed\n";
}
int main(int argc,char**argv){
    if(argc!=6)return 1;
    int id=std::stoi(argv[3]),seconds=std::stoi(argv[4]);
    uint64_t cap=std::stoull(argv[5]);
    std::ifstream f(argv[2]);std::string line,path;Board b{};int ref=0;
    while(std::getline(f,line)){
        std::istringstream s(line);int i,t;if(!(s>>i>>ref)||i!=id)continue;
        for(auto& x:b){if(!(s>>t)||t<0||t>=25)return 2;x=t;}
        s>>path;break;
    }
    if(path.empty()||!solvable(b)||!replay(b,path))return 2;
    int target=int(path.size())-2;
    cpu_set_t mask;CPU_ZERO(&mask);if(sched_getaffinity(0,sizeof(mask),&mask))return 3;
    std::vector<int> cpus;for(int i=0;i<CPU_SETSIZE;i++)if(CPU_ISSET(i,&mask))cpus.push_back(i);
    if(cpus.size()<4)return 3;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    audit(h);
    for(int m=0;m<4;m++){
        auto pid=fork();if(pid<0)return 4;if(pid)continue;
        int cpu=cpus[(id+m)%4];CPU_ZERO(&mask);CPU_SET(cpu,&mask);
        if(sched_setaffinity(0,sizeof(mask),&mask))return 5;
        auto start=Clock::now();
        auto end=start+std::chrono::seconds(seconds);
        uint64_t n=0,eval=0,hits=0;
        auto run=[&](int mode,uint64_t budget){
            TrialSolver d(b,h,1u<<23,mode,path);
            auto r=d.run(target,end,budget);
            n+=d.expanded();eval+=d.evaluations();hits+=d.hits();
            if(r==TrialSolver::Status::found)path=d.path();else path.clear();
            return r;
        };
        auto r=run(m<2?m:m+2,m==1?std::min<uint64_t>(20000000,cap):cap);
        if(m==1&&r==TrialSolver::Status::deadline&&n==20000000&&n<cap&&Clock::now()<end)
            r=run(0,cap-n);
        double elapsed=std::chrono::duration<double>(Clock::now()-start).count();
        if(r==TrialSolver::Status::found&&(!replay(b,path)||int(path.size())<ref||int(path.size())>target))return 6;
        std::ofstream o("results/"+std::to_string(id)+"_"+std::to_string(m)+".csv");
        o.exceptions(std::ios::badbit|std::ios::failbit);
        o<<"case,mode,ref,target,cpu,seconds,cap,status,elapsed,nodes,eval,hits,path\n";
        o<<id<<','<<m<<','<<ref<<','<<target<<','<<cpu<<','<<seconds<<','<<cap<<','
         <<(r==TrialSolver::Status::found?"found":r==TrialSolver::Status::exhausted?"exhausted":n>=cap?"cap":"timeout")
         <<','<<std::fixed<<std::setprecision(6)<<elapsed<<','<<n<<','<<eval<<','<<hits<<','<<path<<'\n';
        o.close();return 0;
    }
    int bad=0;for(int i=0;i<4;i++){int w;if(wait(&w)<0||w)bad=1;}return bad;
}
