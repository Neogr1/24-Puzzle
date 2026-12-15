#include "search.hpp"
#include "layer_beam.hpp"
#include <iostream>
using namespace p24;

auto features(const RankedBeamNode& n){
    Board b=unpack(n.key);int z=n.z(),m=manhattan(b),l=line_conflict(b);
    return std::array<double,7>{chain_base(chain_sum(b,5),m,l,n.h(),z),double(m),double(l),
        double(downhill_degree(b,z)),double(downhill_path(b,z,1u<<z,4)),double(md(z,BLANK)),
        double(rank_v2_quantize(chain_score(b,z,chain_sum(b,5),m,l,n.h(),5)))};
}
int main(int argc,char** argv){
    if(argc!=2)return 2;
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);
    h.fast_lines=h.lazy_partitions=true;
    int id;Board b;
    while(std::cin>>id){
        for(auto& t:b){int n;if(!(std::cin>>n)||n<0||n>=N)return 2;t=n;}
        std::string path;
        if(!(std::cin>>path)||!solvable(b)||!replay(b,path))return 2;
        Board cur=b;std::vector<Key> keys{pack(cur)};
        for(char c:path){
            int z=blank(cur),q=neighbor(z,std::find(LABEL,LABEL+4,c)-LABEL);
            std::swap(cur[z],cur[q]);keys.push_back(pack(cur));
        }
        BeamStats stats;LayerBeam beam(b,h,stats,6);
        bool found=false,lost=false;std::string best;
        auto trace=[&](int depth,const auto& nodes,size_t keep,unsigned cutoff){
            if(lost||depth>40||size_t(depth)>=keys.size())return;
            auto it=std::find_if(nodes.begin(),nodes.end(),[&](const auto& n){return n.key==keys[depth];});
            if(it==nodes.end()){lost=true;return;}
            lost=size_t(it-nodes.begin())>=keep;
            if(it->h()!=cutoff)return;
            auto f=features(*it);
            // Deterministic sample across the tail and head of the partitioned array.
            int count=0;
            for(size_t i=0;i<nodes.size()&&count<12;++i){
                const auto& n=nodes[(i+nodes.size()-6)%nodes.size()];
                if(n.h()!=cutoff||n.key==it->key)continue;
                auto g=features(n);std::cout<<id;
                for(size_t j=0;j<f.size();++j)std::cout<<' '<<f[j]-g[j];
                std::cout<<'\n';++count;
            }
        };
        beam.pass(2048,0x24c0ffeeULL,std::chrono::steady_clock::time_point::max(),best,found,h(b),trace);
    }
}
