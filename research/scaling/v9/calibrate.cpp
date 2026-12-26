#define main hidden
#include "adapt.cpp"
#undef main
int main(int argc,char**argv){
    Puzzle p(7);p.ensemble.resize(6);
    string line;
    p.load(3,6);p.load(4,6);p.load(5,6);
    p.active=&p.ensemble[atoi(argv[1])];
    Node target{p.goal(),48};
    int zero=p.initScore(target,0);cerr<<zero<<endl;
    Board b{};int x;string path;mt19937 rng(561);
    while(cin>>x){
        b[0]=x;for(int i=1;i<49;i++){cin>>x;b[i]=x;}cin>>path;
        if(!p.replay(b,path))abort();
        for(int j=0;j<12;j++){
            int L=path.size(),cut=rng()%(1+L/2);
            Board a=p.advance(b,path.substr(0,j%2?cut:0),false);
            Board g=p.inv(p.advance(p.goal(),path.substr(L-(j%2?0:cut)),true)),r{};
            for(int i=0;i<49;i++)r[i]=g[a[i]];
            int h=p.blank(a);
            if(j%2)h=r[h],r=p.inv(r);
            Node t{r,uint8_t(h)};t.score=p.initScore(t,0);
            for(int i=0;i<=L-cut;i++){
                int l=L-cut-i;cout<<l<<' '<<t.score-zero<<'\n';if(!l)break;
                char ch=path[j%2?L-1-i:i];int m=(find(MOVE,MOVE+4,ch)-MOVE)^(j%2);
                Node u=t;int q=p.adj[t.z][m];swap(u.b[t.z],u.b[q]);u.z=q;u.score=p.delta(t,u,0,m);t=u;
            }
            if(t.b!=p.goal())abort();
        }
    }
}
