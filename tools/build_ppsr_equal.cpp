#include "ppsr.hpp"
#include <iostream>
using namespace p24;
using namespace p24::ppsr;
struct W{Board b;uint32_t code;uint8_t z,len;};
int main(int argc,char** argv){try{
    if(argc!=2)throw std::invalid_argument("equal output");
    std::ofstream f(argv[1]);if(!f)throw std::runtime_error("output");
    uint64_t count=0,states=0,walks=0;
    // BFS order is ASCII lexical D,L,R,U; first path is shortlex minimum.
    std::array<int,4> order{0,1,2,3};
    std::sort(order.begin(),order.end(),[](int a,int b){return LABEL[a]<LABEL[b];});
    for(int root=0;root<N;++root){
        Board id=goal(),p=id;std::vector<W> q{{id,0,uint8_t(root),0}};
        std::unordered_map<Key,uint32_t,Hash> best{{pack(id),0}};
        for(size_t i=0;i<q.size();++i){auto n=q[i];if(n.len==12)continue;
            for(int m:order){int z=neighbor(n.z,m);if(z<0)continue;auto b=n.b;std::swap(b[n.z],b[z]);
                if(best.emplace(pack(b),uint32_t(q.size())).second)q.push_back({b,n.code|(uint32_t(m)<<(2*n.len)),uint8_t(z),uint8_t(n.len+1)});
            }}
        states+=q.size();
        auto dfs=[&](auto&& self,int z,int prev,unsigned n,uint32_t code)->void{
            ++walks;
            const auto& w=q.at(best.at(pack(p)));
            if(w.len<n)return;
            if(w.code!=code){auto a=decode(code,n),b=decode(w.code,w.len);
                if(!(b<a)||w.len!=n||permutation(root,code,n)!=permutation(root,w.code,w.len))throw std::logic_error("equal rule");
                f<<root<<' '<<a<<' '<<b<<'\n';++count;
                return; // prefix canonicalization suffices for this bounded dictionary
            }
            if(n==12)return;
            for(int m:order){if(prev>=0&&m==(prev^1))continue;int nz=neighbor(z,m);if(nz<0)continue;
                std::swap(p[z],p[nz]);self(self,nz,m,n+1,code|(uint32_t(m)<<(2*n)));std::swap(p[z],p[nz]);}
        };
        dfs(dfs,root,-1,0,0);
    }
    if(!f||!count)throw std::logic_error("empty equal");
    std::cout<<"EQUAL rules "<<count<<" BFS "<<states<<" walks "<<walks<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
