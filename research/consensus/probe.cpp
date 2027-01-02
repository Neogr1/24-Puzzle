#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../neighbors/edge.hpp"
#include "quota.hpp"
#include <omp.h>

int main(){
    std::vector<Board> boards;
    for(std::string line;std::getline(std::cin,line);){
        std::istringstream in(line);
        Board b;
        for(auto& t:b){int v;if(!(in>>v)||v<0||v>=25)return 2;t=v;}
        std::string extra;
        if(in>>extra||!solvable(b)||b==goal())return 2;
        boards.push_back(b);
    }
    if(boards.empty())return 2;
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p);
    FastEdge hard(mix_edge(EdgeRank(),EdgeRank("research/neighbors/easy.txt"),3));
    FastEdge trace(EdgeRank("research/trajectory/trace.txt"));
    const Quota ranks[]={{hard,trace,0},{trace,hard,0},{trace,hard,8},{trace,hard,2}};
    std::cout<<"row,model,expanded,seconds,path"<<std::endl;
    #pragma omp parallel for schedule(dynamic)
    for(int i=0;i<int(boards.size());i++){
        for(int j=0;j<4;++j){
            int m=(j+i)%4;
            auto start=Clock::now();
            auto r=run<true>(atlas,boards[i],8192,181,0,181,Clock::time_point::max(),&ranks[m]);
            if(r.moves.empty()||!replay(boards[i],r.moves))std::abort();
            double sec=std::chrono::duration<double>(Clock::now()-start).count();
            #pragma omp critical
            std::cout<<i<<','<<m<<','<<r.expanded<<','<<sec<<','<<r.moves<<std::endl;
        }
    }
}
