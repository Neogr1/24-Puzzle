#include "search.hpp"
#include "layer_beam.hpp"
#include "reverse_fast_near.hpp"
#include <iostream>
using namespace p24;
using Clock=std::chrono::steady_clock;
int main(int argc,char** argv){try{
    if(argc!=2)throw std::invalid_argument("DB");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=h.lazy_partitions=true;
    reverse_residual::FastNear fast(h.pdbs[0]);reverse_residual::Evaluator full(h.pdbs[0]);
    std::cout<<"case,reference,first_drop,h_delta,retained,base_dead,fast_dead,int_dead,loose_fast_dead,loose_int_dead,teacher_h,teacher_fast,teacher_int,fast_ns,int_ns,solution\n";
    int id,d;Board b{};
    while(std::cin>>id>>d){
        for(auto& t:b){int n;if(!(std::cin>>n)||n<0||n>=N)throw std::logic_error("tile");t=uint8_t(n);}
        std::string path;if(!(std::cin>>path)||!solvable(b)||int(path.size())!=d||!replay(b,path))throw std::logic_error("reference");
        auto cur=b;std::vector<Key> keys{pack(cur)};
        for(char ch:path){reverse_corner::step(cur,reverse_corner::move_id(ch));keys.push_back(pack(cur));}
        BeamStats stats;LayerBeam beam(b,h,stats,6);
        bool found=false;std::string best;
        int drop=0,delta=0,teacher_h=0,teacher_fast=0,teacher_int=0;
        uint64_t retained=0,base_dead=0,fast_dead=0,int_dead=0,loose_fast_dead=0,loose_int_dead=0,fast_ns=0,int_ns=0;
        auto trace=[&](int depth,const auto& nodes,size_t keep,unsigned cutoff){
            if(drop||depth>=d)return;
            auto it=std::find_if(nodes.begin(),nodes.end(),[&](const auto& n){return n.key==keys[depth];});
            if(it==nodes.end())throw std::logic_error("missing reference");
            if(size_t(it-nodes.begin())<keep)return;
            drop=depth;delta=int(it->h())-int(cutoff);
            auto teacher=unpack(it->key);teacher_h=it->h();
            int target=d-depth+2;
            teacher_fast=fast.eval(teacher,target).fractional;
            teacher_int=full.eval(teacher,false,nullptr,target,64).fractional;
            if(std::max({teacher_h,teacher_fast,teacher_int})>d-depth)throw std::logic_error("teacher bound");
            // All retained candidates at the actual first loss. No teacher
            // information influences the beam ordering. Test hypothetical
            // exact-length and +2-length improvement thresholds.
            for(size_t i=0;i<keep;++i){
                const auto& n=nodes[i];auto v=unpack(n.key);++retained;
                base_dead+=int(n.h())>=target;
                auto stamp=Clock::now();auto f=fast.eval(v,target).fractional;
                fast_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-stamp).count();
                fast_dead+=std::max<int>(n.h(),f)>=target;
                auto u=Clock::now();auto a=full.eval(v,false,nullptr,target,64).fractional;
                int_ns+=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-u).count();
                if(a<f)throw std::logic_error("integer weakened");
                int_dead+=std::max<int>(n.h(),a)>=target;
                int loose=target+2;
                loose_fast_dead+=std::max<int>(n.h(),fast.eval(v,loose).fractional)>=loose;
                loose_int_dead+=std::max<int>(n.h(),full.eval(v,false,nullptr,loose,64).fractional)>=loose;
            }
        };
        beam.pass(2048,0x24c0ffeeULL,Clock::time_point::max(),best,found,h(b),trace);
        if(!found||!replay(b,best)||int(best.size())<d||(!drop&&int(best.size())!=d))throw std::logic_error("solution");
        std::cout<<id<<','<<d<<','<<drop<<','<<delta<<','<<retained<<','<<base_dead<<','<<fast_dead<<','<<int_dead<<','<<loose_fast_dead<<','<<loose_int_dead<<','<<teacher_h<<','<<teacher_fast<<','<<teacher_int<<','<<fast_ns<<','<<int_ns<<','<<best.size()<<'\n';
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
