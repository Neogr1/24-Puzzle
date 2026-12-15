#include "search.hpp"
#include "layer_beam.hpp"
#include <iostream>
using namespace p24;

// Compare paired passes on boards without known optimal distances.
int main(int argc,char** argv){
    if(argc!=2)return 2;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);
    h.fast_lines=h.lazy_partitions=true;
    int id,d;Board b;
    std::cout<<"case,mode,length,expanded,seconds\n";
    while(std::cin>>id>>d){
        for(auto& t:b){int n;if(!(std::cin>>n)||n<0||n>=N)return 2;t=n;}
        if(!solvable(b)||d!=-1)return 2;
        for(int i=0;i<4;++i){
            int mode=(i+id)%4;
            BeamStats stats;LayerBeam beam(b,h,stats,6+mode%2,mode>=2);
            bool found=false;std::string best;
            using Clock=std::chrono::steady_clock;
            auto start=Clock::now();
            beam.pass(8192,0x24c0ffeeULL,Clock::time_point::max(),best,found,h(b));
            auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
            if(!found||!replay(b,best))return 3;
            std::cout<<id<<','<<mode<<','<<best.size()<<','<<stats.expanded<<','<<elapsed<<'\n';
        }
    }
}
