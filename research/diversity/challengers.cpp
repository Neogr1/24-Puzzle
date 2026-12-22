// Learn using only witnesses from unrelated uniformly shuffled puzzles.
#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include "../rank/local.hpp"
#include <fstream>
#include <iostream>
#include <random>
int main(int argc,char**argv){
    if(argc!=2)return 2;
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p);
    std::mt19937 rng(247772);
    LocalRank model;
    std::string id,path;
    auto emit=[&](const State& n){
        Eval e(atlas,n.b,n.z);
        uint8_t a[3]={uint8_t(n.z),uint8_t(e.sum[0]),uint8_t(e.sum[1])};
        std::cout.write((char*)a,3);
        std::cout.write((char*)n.b.data(),25);
    };
    while(std::cin>>id>>path){
        Board start;
        for(auto&t:start){int u;if(!(std::cin>>u)||u<0||u>=25)return 2;t=u;}
        if(!solvable(start)||!replay(start,path)||path.size()<32)return 2;
        std::vector<Board> v{start};
        auto b=start;int z=blank(b);
        for(char c:path){
            int m=std::find(LABEL,LABEL+4,c)-LABEL,q=neighbor(z,m);
            std::swap(b[z],b[q]);v.push_back(b);z=q;
        }
        for(int i=0;i<std::stoi(argv[1]);i++){
            int k=3+rng()%14,len=10+rng()%(path.size()-k-9);
            int u=rng()%(v.size()-k-len),dir=(rng()&1)?1:-1;
            int from=dir>0?u:u+k+len,to=from+dir*(k+len);
            Perm target=inverse(v[to]);
            auto relative=[&](int at){
                State x{v[at],uint8_t(blank(v[at]))};
                for(auto&t:x.b)t=target[t];
                return x;
            };
            State pos=relative(from+dir*k),alt=relative(from);
            // A short beam guided by the frozen ranker. Forbid the
            // demonstrated initial step. Do not supply the known path to scoring.
            struct Item{State n; int prev,score;};
            const int width=1+(rng()%6);
            std::vector<Item> beam{{alt,-1,0}},next;
            int avoid=blank(v[from+dir]);
            for(int j=0;j<k;++j){
                next.clear();
                for(const auto& node:beam){
                    auto& u=node.n;
                    Eval e(atlas,u.b,u.z);
                    for(int m=0;m<4;++m){
                        int q=neighbor(u.z,m);
                        if(q<0 || q==node.prev || (j==0 && q==avoid))continue;
                        int tile=u.b[q];
                        State child=u;
                        std::swap(child.b[u.z],child.b[q]);
                        child.z=q;
                        int a=e.child(0,tile,q,u.z),b=e.child(1,tile,q,u.z);
                        int score=model(child.b,q,a,b);
                        next.push_back({child,u.z,score});
                    }
                }
                if(next.empty())return 3;
                std::stable_sort(next.begin(),next.end(),[](const Item& a,const Item& b){return a.score<b.score;});
                if(next.size()>size_t(width))next.resize(width);
                beam.swap(next);
            }
            alt=beam[rng()%beam.size()].n;
            emit(pos);emit(alt);
        }
    }
}
