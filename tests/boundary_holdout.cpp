#include "search.hpp"
#include "layer_beam.hpp"
#include <iostream>
using namespace p24;

// Optional split compares one wide pass to two independent half-width passes.
int main(int argc,char** argv){
    bool blend=argc==3&&std::string(argv[2])=="blend";
    bool split=blend||(argc==3&&std::string(argv[2])=="split");
    if(argc!=2&&!split)return 2;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);
    h.fast_lines=h.lazy_partitions=true;
    int id,d;Board b;
    std::cout<<"case,mode,length,expanded,seconds";
    if(split)std::cout<<",reference,peak_records";
    std::cout<<'\n';
    while(std::cin>>id>>d){
        for(auto& t:b){int n;if(!(std::cin>>n)||n<0||n>=N)return 2;t=n;}
        if(!solvable(b)||(!split&&d!=-1))return 2;
        if(split&&d>=0){
            std::string witness;
            if(!(std::cin>>witness)||int(witness.size())!=d||!replay(b,witness))return 2;
        }
        for(int i=0;i<(blend?1:4);++i){
            int mode=blend?0:(i+id)%4;
            // Split modes: 0 wide core, 1 narrow core, 2 narrow diverse, 3 narrow learned diverse.
            int rank=split?(mode>=2?7:6):6+mode%2;
            BeamStats stats;LayerBeam beam(b,h,stats,rank,split?mode==3:mode>=2);
            bool found=false;std::string best;
            using Clock=std::chrono::steady_clock;
            auto start=Clock::now();
            if(blend)beam.pass<true>(8192,0x24c0ffeeULL,Clock::time_point::max(),best,found,h(b));
            else beam.pass(split&&mode?4096:8192,0x24c0ffeeULL,Clock::time_point::max(),best,found,h(b));
            auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
            if(!found||!replay(b,best)||int(best.size())<d)return 3;
            std::cout<<id<<','<<(blend?4:mode)<<','<<best.size()<<','<<stats.expanded<<','<<elapsed;
            if(split)std::cout<<','<<d<<','<<stats.peak_records;
            std::cout<<'\n';
        }
    }
}
