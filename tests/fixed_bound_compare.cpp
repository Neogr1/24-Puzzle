#include "search.hpp"
#include "edge_exhaustion.hpp"
#include "root_bounded_dfs.hpp"
#include <fstream>
#include <sstream>
#include <iomanip>
using namespace p24;
// Auxiliary microbenchmark on fixed, already excluded bounds. No claims
// about solve rate. Each timed query includes a fresh table allocation.
template<class Solver> void trial(const Heuristic& h,const Board& b,int id,int bound,int rep,const char* arm,double budget){
    auto start=Clock::now();
    Solver d(b,h,1u<<23);
    auto init=Clock::now();
    auto status=d.run(bound, start+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(budget)));
    double elapsed=std::chrono::duration<double>(Clock::now()-start).count();
    if(status==Solver::Status::found)throw std::logic_error("witness contradicts earlier lower bound");
    std::cout<<id<<','<<bound<<','<<rep<<','<<arm<<','<<(status==Solver::Status::exhausted)<<','<<std::setprecision(10)
             <<elapsed<<','<<std::chrono::duration<double>(init-start).count()<<','<<d.expanded()<<','<<d.evaluations()<<std::endl;
}
int main(int argc,char**argv){
    if(argc!=4)throw std::invalid_argument("DB bounds seconds");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    std::ifstream input(argv[2]);if(!input)throw std::invalid_argument("no corpus");
    int id,bound,order=0;double time=std::stod(argv[3]);
    std::cout<<"case,bound,order,mode,complete,elapsed,init,nodes,eval"<<std::endl;
    while(input>>id>>bound){
        Board b{};
        for(auto& t:b){int x;if(!(input>>x)||x<0||x>=N)throw std::invalid_argument("tile");t=x;}
        if(!solvable(b))throw std::logic_error("parity");
        for(int i=0;i<2;++i){
            if((order+i)%2==0)trial<EdgeExhaustionDFS>(h,b,id,bound,i,"edge",time);
            else trial<RootBoundedDFS>(h,b,id,bound,i,"root",time);
        }
        ++order;
    }
}
