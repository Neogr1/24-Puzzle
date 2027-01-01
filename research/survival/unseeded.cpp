// Two fixed restarts, no witness, case label or incumbent in the input.
#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../neighbors/edge.hpp"
#include "access.hpp"
#include <omp.h>

struct FirstVisit {
    const FastEdge& base;
    int weight;
    int operator()(const Board& b,int z,int a,int c) const {
        int score=base(b,z,a,c);
        if(!weight)return score;
        auto f=access_rank::measure(b,z);
        auto d=access_rank::measure(inverse(b),b[z]);
        return score+weight*(f.sum+d.sum+4*(f.peak+d.peak));
    }
};
int main(int argc,char** argv){
    bool extra=argc==2&&std::string(argv[1])=="switch5";
    if(argc!=1&&!extra)return 2;
    std::vector<Board> inputs;
    std::string line;
    while(std::getline(std::cin,line)){
        std::istringstream in(line);
        Board b;
        for(auto& t:b){
            int x;
            if(!(in>>x)||x<0||x>=N)return 2;
            t=x;
        }
        std::string rest;
        if(in>>rest||!solvable(b)||b==goal())return 2;
        inputs.push_back(b);
    }
    if(inputs.empty())return 2;
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p);
    FastEdge base(mix_edge(EdgeRank(),EdgeRank("research/neighbors/easy.txt"),1));
    std::cout<<"row,weight,schedule,expanded,seconds,path"<<std::endl;
    #pragma omp parallel for schedule(dynamic)
    for(int i=0;i<int(inputs.size());++i){
        for(int j=0;j<2;++j){
            int w=((i+j)%2)*(extra?100:40);
            FirstVisit rank{base,w};
            for(int s:{0,2,6}){
                if(extra!=(s==6))continue;
                auto start=Clock::now();
                auto a=run<true>(atlas,inputs[i],8192,s==6?5:s==2?0:181,s==2?24:0,181,
                                 Clock::time_point::max(),&rank);
                double seconds=std::chrono::duration<double>(Clock::now()-start).count();
                if(!replay(inputs[i],a.moves))std::abort();
                #pragma omp critical
                std::cout<<i<<','<<w<<','<<s<<','<<a.expanded<<','<<seconds<<','<<a.moves<<std::endl;
            }
        }
    }
}
