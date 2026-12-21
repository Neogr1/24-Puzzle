// Learn using only witnesses from unrelated uniformly shuffled puzzles.
#define RELATIVE_BEAM_LIBRARY
#define RELATIVE_SHARED
#include "../relative_beam.cpp"
#include <fstream>
#include <iostream>
#include <random>
int main(int argc,char**argv){
    if(argc!=2)return 2;
    Pdb p("6666","db",true,true,false,0,true);
    Atlas atlas(p);
    std::mt19937 rng(241972);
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
            int k=1+rng()%13,len=5+rng()%(path.size()-k-4);
            int u=rng()%(v.size()-k-len),dir=(rng()&1)?1:-1;
            int from=dir>0?u:u+k+len,to=from+dir*(k+len);
            Perm target=inverse(v[to]);
            auto relative=[&](int at){
                State x{v[at],uint8_t(blank(v[at]))};
                for(auto&t:x.b)t=target[t];
                return x;
            };
            State pos=relative(from+dir*k),alt=relative(from);
            int prev=-1,avoid=blank(v[from+dir]);
            for(int j=0;j<k;j++){
                int choices[4],good[4],w=0,g=0;int q0=alt.z;
                for(int m=0;m<4;m++){
                    int q=neighbor(q0,m);if(q<0||q==prev||(!j&&q==avoid))continue;
                    int t=alt.b[q];
                    if(md(q,t)>md(q0,t))good[g++]=q;
                    choices[w++]=q;
                }
                if(!w)return 3;
                int q=g&&rng()%100<67?good[rng()%g]:choices[rng()%w];std::swap(alt.b[q],alt.b[q0]);alt.z=q;prev=q0;
            }
            emit(pos);emit(alt);
        }
    }
}
