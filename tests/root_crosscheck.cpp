#include "search.hpp"
#include "root_bounded_dfs.hpp"
#include <iostream>
#include <random>
using namespace p24;
int main(int argc,char** argv){
    if(argc!=2)return 1;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    std::mt19937 rng(241218);
    int checked=0,found=0,exhausted=0,interruptions=0;uint64_t visits=0,hits=0;
    for(int i=0;i<240;i++){
        Board b=goal();int z=blank(b),prev=-1;
        for(int k=0;k<25+i%36;++k){
            int m,p;do{m=int(rng()%4);p=neighbor(z,m);}while(p<0||(prev>=0&&m==(prev^1)));
            std::swap(b[z],b[p]);z=p;prev=m;
        }
        int bound=h(b)+2*(i%4);
        BoundedPolisher ref(b,h,1u<<15);
        auto status=ref.run(bound,Clock::now()+std::chrono::seconds(1));
        if(status==BoundedPolisher::Status::deadline)throw std::logic_error("reference timeout");
        bool ok=status==BoundedPolisher::Status::found;
        for(size_t size:{1u,256u,32768u}){
            using D=RootBoundedDFS;
            D test(b,h,size);
            auto stop=test.run(bound,Clock::now()+std::chrono::seconds(2),7);
            if(stop==D::Status::deadline)++interruptions;
            auto actual=test.run(bound,Clock::now()+std::chrono::seconds(2));
            if(actual==D::Status::deadline||(actual==D::Status::found)!=ok)throw std::logic_error("different reachability");
            if(ok&&(!replay(b,test.path())||test.path().size()!=ref.path().size()))throw std::logic_error("bad output");
            ++checked;found+=ok;exhausted+=!ok;visits+=test.expanded();hits+=test.hits();
        }
    }
    std::cout<<"Cross-checked "<<checked<<" queries, found="<<found<<" exhausted="<<exhausted<<" interrupted before retry="<<interruptions<<" expanded="<<visits<<" TT hits="<<hits<<'\n';
}
