// Relative trajectories with two kinds of counterfactuals. No public labels.
#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../neighbors/edge.hpp"
#include <omp.h>

struct Walk {
    std::vector<Board> boards;
    explicit Walk(Board b,const std::string& moves):boards{b}{
        if(!solvable(b)||!replay(b,moves)||moves.size()<40)
            throw std::runtime_error("invalid training path");
        for(char c:moves){
            int z=blank(b),q=neighbor(z,std::find(LABEL,LABEL+4,c)-LABEL);
            std::swap(b[z],b[q]);
            boards.push_back(b);
        }
    }
    State relative(int start,int end)const{
        State x{boards[start],uint8_t(blank(boards[start]))};
        Board target=inverse(boards[end]);
        for(auto& t:x.b)t=target[t];
        return x;
    }
};
using Row=std::array<uint8_t,28>;
Row encode(const Atlas& atlas,const State& x){
    Eval e(atlas,x.b,x.z);
    Row r{x.z,uint8_t(e.sum[0]),uint8_t(e.sum[1])};
    std::copy(x.b.begin(),x.b.end(),r.begin()+3);
    return r;
}
struct Choice: State { int prev,score; };
State diversion(const State& root,int avoid,int steps,int width,const FastEdge& rank,
                const Atlas& atlas,std::mt19937& rng){
    std::vector<Choice> layer{{root,avoid,0}},next;
    for(int j=0;j<steps;++j){
        next.clear();
        for(auto& n:layer){
            Eval e(atlas,n.b,n.z);
            for(int m=0;m<4;++m){
                int q=neighbor(n.z,m);
                if(q<0||q==n.prev)continue;
                auto child=n;
                int t=n.b[q];
                std::swap(child.b[q],child.b[n.z]);
                child.prev=n.z;child.z=q;
                child.score=rank(child.b,q,e.child(0,t,q,n.z),e.child(1,t,q,n.z));
                next.push_back(child);
            }
        }
        if(int(next.size())>width){
            std::partial_sort(next.begin(),next.begin()+width,next.end(),[](auto& a,auto& b){
                return a.score!=b.score?a.score<b.score:a.b<b.b;
            });
            next.resize(width);
        }
        layer.swap(next);
    }
    return layer[rng()%layer.size()];
}
int main(){
    std::vector<Walk> walks;
    std::string name,path;
    while(std::cin>>name>>path){
        Board b;
        for(auto& t:b){int x;if(!(std::cin>>x)||x<0||x>=N)return 2;t=x;}
        walks.emplace_back(b,path);
    }
    if(walks.size()!=300)return 2;
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p);
    FastEdge rank(mix_edge(EdgeRank(),EdgeRank("research/neighbors/easy.txt"),1));
    // Fixed order per board. A record holds root, expert, competing endpoint,
    // then the number of moves taken and the witness length from the root.
    #pragma omp parallel for ordered schedule(dynamic)
    for(int i=0;i<int(walks.size());++i){
        std::mt19937 rng(20270111u+i);
        const auto& w=walks[i];
        std::vector<uint8_t> out;
        for(int j=0;j<800;){
            int k=j%2?4+rng()%15:1;
            int len=k+8+rng()%(w.boards.size()-k-8);
            int u=rng()%(w.boards.size()-len);
            int dir=(rng()%2)?1:-1;
            int start=dir>0?u:u+len,end=start+dir*len;
            auto root=w.relative(start,end),pos=w.relative(start+dir*k,end);
            auto alt=diversion(root,blank(w.boards[start+dir]),k,1+rng()%8,rank,atlas,rng);
            if(alt.b==pos.b&&alt.z==pos.z)continue;
            for(auto& x:{root,pos,alt}){
                auto r=encode(atlas,x);
                out.insert(out.end(),r.begin(),r.end());
            }
            out.push_back(k);out.push_back(len);++j;
        }
        #pragma omp ordered
        {
            std::cout.write(reinterpret_cast<const char*>(out.data()),out.size());
            if(!std::cout)std::abort();
        }
    }
}
