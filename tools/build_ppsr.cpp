#include "ppsr.hpp"
#include <iostream>
using namespace p24;
using namespace p24::ppsr;
struct Witness{Board b;uint32_t code;uint8_t z,len;};
int main(int argc,char** argv){try{
    if(argc!=2)throw std::invalid_argument("usage: ppsr_build output");
    std::ofstream f(argv[1]);if(!f)throw std::runtime_error("output");
    std::array<uint64_t,15> histogram{};uint64_t states=0,walks=0;
    for(int root=0;root<N;++root){
        const auto id=goal();
        std::vector<Witness> bfs{{id,0,uint8_t(root),0}};
        std::unordered_map<Key,uint32_t,Hash> best{{pack(id),0}};
        for(size_t i=0;i<bfs.size();++i){
            auto n=bfs[i];if(n.len==12)continue;
            for(int m=0;m<4;++m){int q=neighbor(n.z,m);if(q<0)continue;
                auto b=n.b;std::swap(b[n.z],b[q]);
                if(best.emplace(pack(b),uint32_t(bfs.size())).second)bfs.push_back({b,n.code|(uint32_t(m)<<(2*n.len)),uint8_t(q),uint8_t(n.len+1)});
            }
        }
        states+=bfs.size();Board p=id;
        auto dfs=[&](auto&& self,int z,int prev,unsigned len,uint32_t code)->void{
            ++walks;
            if(len>=2){
                auto it=best.find(pack(p));
                if(it!=best.end()){
                    auto n=bfs[it->second];
                    if(n.len<len){
                        Rule r{uint8_t(root),uint8_t(len),n.len,code,n.code};verify(r);
                        f<<root<<' '<<len<<' '<<code<<' '<<unsigned(n.len)<<' '<<n.code<<'\n';
                        ++histogram[len];return;
                    }
                }
            }
            if(len==14)return;
            for(int m=0;m<4;++m){if(prev>=0&&m==(prev^1))continue;int q=neighbor(z,m);if(q<0)continue;
                std::swap(p[z],p[q]);self(self,q,m,len+1,code|(uint32_t(m)<<(2*len)));std::swap(p[z],p[q]);}
        };
        dfs(dfs,root,-1,0,0);
        std::cerr<<"root "<<root<<" BFS "<<bfs.size()<<'\n';
    }
    if(!f)throw std::runtime_error("rule write");
    std::cout<<"BFS states "<<states<<" walks "<<walks<<'\n';
    for(unsigned n=2;n<=14;++n)if(histogram[n])std::cout<<"rules length "<<n<<": "<<histogram[n]<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
