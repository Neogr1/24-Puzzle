#ifdef main
#undef main
#endif
#define main unused
#include "../v15/cache.cpp"
#undef main
#include <bits/stdc++.h>
struct Trace{vector<Board> b;vector<int> z;};
struct Pair{Board a,b;uint8_t x,y,steps;int16_t reward;};
#ifndef TRAIN
int main(int argc,char**argv){
    int seed=stoi(argv[1]),cases=stoi(argv[2]);mt19937 rng(502370+seed*19);
    Puzzle p(7);p.ensemble.resize(7);for(int i=3;i<=6;i++)p.load(i,6);
    int t;Board b{};string path;vector<Trace> corpus;
    while(cin>>t){
        b[0]=t;for(int j=1;j<49;j++){cin>>t;b[j]=t;}cin>>path;
        assert(p.replay(b,path));
        int z=p.blank(b);Trace a{{b},{z}};
        for(char ch:path){
            int q=p.adj[z][find(MOVE,MOVE+4,ch)-MOVE];
            swap(b[z],b[q]);z=q;a.b.push_back(b);a.z.push_back(z);
        }
        corpus.push_back(move(a));
    }
    assert(corpus.size()==384);
    ofstream out("/tmp/mine18-"+to_string(seed),ios::binary);
    Node cur[16]{},next[64]{};
    int held=seed==8;
    for(int r=0;r<cases;r++){
        auto& c=corpus[held?352+rng()%32:rng()%352];
        int len=c.b.size()-1;
        int d=12+max(int(rng()%(len-11)),int(rng()%(len-11)));
        int start=rng()%(len-d+1),end=start+d,dir=1;
        if(rng()%2){swap(start,end);dir=-1;}
        int k=1+rng()%min(d-1,1+int(rng()%36));
        Board inv=p.inv(c.b[end]);
        auto rel=[&](int j){Board a{};for(int i=0;i<49;i++)a[i]=inv[c.b[j][i]];return a;};
        auto pos=rel(start+k*dir);int x=c.z[start+k*dir];
        Board root=rel(start);
        if(r%5==0){
            Pair z{pos,root,uint8_t(x),uint8_t(c.z[start]),uint8_t(k),int16_t(-785*k)};
            out.write((char*)&z,sizeof(z));continue;
        }
        p.active=&p.ensemble[(r%3==0)?6:5];
        Node a{root,uint8_t(c.z[start])};
        a.score=p.initScore(a,0);a.fwd[49]=a.rev[49]=25;
        for(int i=0;i<49;i++){
            a.fwd[i]=i==a.z?25:p.unit[i][a.b[i]];
            a.rev[i]=i==a.b[a.z]?25:p.unit[i][a.pos[i]];
        }
        cur[0]=a;int size=1,width=1<<(rng()%4);
        for(int j=0;j<k;j++){
            int n=0;
            for(int i=0;i<size;i++){
                auto& u=cur[i];
                for(int m=0;m<4;m++){
                    int q=p.adj[u.z][m];
                    if(q<0||(j==0?q==c.z[start+dir]:m==(u.prev[0]^1)))continue;
                    p.materialize(next[n++],u,{0,0,0,p.delta(u,q,m),uint8_t(m),uint8_t(q)},0);
                }
            }
            if(n>width)nth_element(next,next+width,next+n,[](auto& a,auto& b){return a.score<b.score;});
            size=min(n,width);copy_n(next,size,cur);
        }
        auto& neg=cur[rng()%size];
        if(neg.b==pos)continue;
        Pair z{pos,neg.b,uint8_t(x),neg.z,uint8_t(k),0};
        out.write((char*)&z,sizeof(z));
    }
    return 0;
}
#endif
