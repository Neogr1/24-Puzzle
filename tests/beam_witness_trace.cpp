#include "search.hpp"
#include "layer_beam.hpp"
#include <iostream>
using namespace p24;

// Input: id, reference distance, 25 tiles and one replayable optimal witness (space-separated).
int main(int argc,char** argv){
    if(argc!=2&&argc!=3)return 2;
    int mode=argc==3?std::stoi(argv[2]):6;
    bool learned=mode==9||mode==10;
    if(learned)mode-=3;
    if(mode<6||mode>8)return 2;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);
    h.fast_lines=h.lazy_partitions=true;
    std::cout<<"case,width,reference,first_drop,h_minus_cutoff,solution\n";
    int id,d;
    while(std::cin>>id>>d){
        Board b{};
        for(auto& t:b){int n;if(!(std::cin>>n)||n<0||n>=N)return 2;t=uint8_t(n);}
        std::string path;
        if(!(std::cin>>path)||!solvable(b)||int(path.size())!=d||!replay(b,path))return 2;
        Board cur=b;std::vector<Key> keys{pack(cur)};
        for(char c:path){
            int z=blank(cur),q=neighbor(z,std::find(LABEL,LABEL+4,c)-LABEL);
            std::swap(cur[z],cur[q]);keys.push_back(pack(cur));
        }
        for(int width:{512,2048,8192}){
            BeamStats stats;LayerBeam beam(b,h,stats,mode,learned);
            int drop=0,delta=0;bool found=false;std::string best;
            auto trace=[&](int depth,const auto& nodes,size_t keep,unsigned cutoff){
                if(drop||depth>=d)return;
                auto it=std::find_if(nodes.begin(),nodes.end(),[&](const auto& n){return n.key==keys[depth];});
                if(it==nodes.end())throw std::logic_error("missing reference successor");
                if(size_t(it-nodes.begin())>=keep){drop=depth;delta=int(it->h())-int(cutoff);}
            };
            beam.pass(width,0x24c0ffeeULL,std::chrono::steady_clock::time_point::max(),best,found,h(b),trace);
            if(found&&(!replay(b,best)||int(best.size())<d))return 3;
            if(!drop&&(!found||int(best.size())!=d))return 4;
            std::cout<<id<<','<<width<<','<<d<<','<<drop<<','<<delta<<','<<(found?int(best.size()):-1)<<'\n';
        }
    }
}
