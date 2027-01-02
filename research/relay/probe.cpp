// Run the first three passes of 35 exactly once. Test the fourth pass
// from the same incumbent, without feeding a sibling's result to it.
#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../neighbors/edge.hpp"
#include <omp.h>
#include "fork.hpp"

struct Tail {
    const FastEdge& rank;
    int cutoff;
    int operator()(const Board& b,int z,int a,int c)const{return rank(b,z,a,c);}
    int limit(int depth,int width)const{return depth<cutoff?width:width/4;}
};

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
    std::cout<<"row,pass,upper,expanded,path"<<std::endl;
    #pragma omp parallel for schedule(dynamic)
    for(int i=0;i<int(boards.size());i++){
        int upper=181;
        auto step=[&](const char* tag,const FastEdge& rank,int w,int first,int period,bool advance=false,int cutoff=181){
            Tail policy{rank,cutoff};
            auto r=run<true>(atlas,boards[i],w,first,period,upper,Clock::time_point::max(),&policy);
            #pragma omp critical
            std::cout<<i<<','<<tag<<','<<upper<<','<<r.expanded<<','<<r.moves<<std::endl;
            if(advance&&!r.moves.empty())upper=r.moves.size();
        };
        step("seed",trace,512,181,0,true);
        step("back",hard,2048,0,0,true);
        step("forward",trace,8192,181,0,true);
        step("alternating",hard,8192,0,24);
        step("reverse",hard,8192,0,0);
        step("reverse_trace",trace,8192,0,0);
        step("alt_trace",trace,8192,0,24);
        step("taper_alt",hard,8192,0,24,false,44);
        step("taper_rev",trace,8192,0,0,false,44);
        for(bool test_trace:{false,true}){
            auto r=fork_reverse(atlas,boards[i],8192,upper,Clock::time_point::max(),
                                test_trace?trace:hard,181);
            #pragma omp critical
            std::cout<<i<<','<<(test_trace?"fork_trace":"fork_hard")<<','<<upper<<','
                     <<r.expanded<<','<<r.moves<<std::endl;
        }
    }
}
