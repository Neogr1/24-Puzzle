#include "border.h"
#include <cassert>
#include <cmath>
int main(int argc,char**argv){
    int part=stoi(argv[1]);
    Puzzle p(7);p.ensemble.resize(7);
    for(int i=3;i<=6;i++)p.load(i,6);
    int weights[2][10000];
    for(int i:{0,1}){
        ifstream in(i?"w8.txt":"w7.txt");int x;
        for(auto& v:weights[i]){in>>x;assert(in);v=lround(x*(i?1.5:.5));}
    }
    for(int id=part;id<16384;id+=8){
        mt19937 rng(615403+id);
        Board b=p.goal();int z=48,prev=-1;
        int walk=76+rng()%105;
        for(int k=0;k<walk;k++){
            int m,q;
            do{m=rng()%4;q=p.adj[z][m];}while(q<0||m==(prev^1));
            swap(b[z],b[q]);z=q;prev=m;
        }
        p.active=&p.ensemble[id%4?5:6];p.early=0;
        p.ready=false;p.sample.seed(rng());p.stop=8+rng()%16;
        p.avoid=-1;p.left=4096;
        p.beam(b,64,1000,0,256,0,Clock::time_point{},true,z);
        if(!p.ready)continue;
        p.stop=-1;
        int score[2][2]{},lens[2]{};
        assert(p.edge[0].score<=p.edge[1].score);
        for(int t:{0,1}){
            auto& e=p.edge[t];
            for(int i:{0,1}){
                score[t][i]=e.score;
                for(int j=0;j<36;j++)score[t][i]+=10*(weights[i][e.c[j]]+weights[i][e.d[j]]);
            }
            p.left=4096;p.avoid=e.prev[0]^1;
            auto ans=p.beam(e.b,24,1000,0,256,0,Clock::time_point{},true,e.z);
            lens[t]=ans.path.size();
            if(lens[t])assert(p.replay(e.b,ans.path));
        }
        cout<<id<<" "<<lens[0]<<" "<<lens[1]<<" "<<(score[1][0]<score[0][0])<<" "<<(score[1][1]<score[0][1])<<"\n";
    }
}
