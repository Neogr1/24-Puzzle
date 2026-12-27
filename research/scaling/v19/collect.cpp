#include "teacher.h"
#include <cassert>
struct Row {
    Board b;uint8_t z,expert,model;
    uint16_t id,span,width;
    int16_t len[4];
    uint16_t nodes[4];
};
static_assert(sizeof(Row)==74);
int main(int argc,char**argv){
    int part=stoi(argv[1]),samples=stoi(argv[2]);
    Puzzle p(7);p.ensemble.resize(7);for(int j=3;j<=6;j++)p.load(j,6);
    ofstream out("/tmp/roll19-"+to_string(part),ios::binary);
    for(int id=0;id<384;id++){
        Board b;for(auto& v:b){int t;cin>>t;v=t;}
        string path;cin>>path;assert(p.replay(b,path));
        if(id%8!=part)continue;
        vector<Board> chain{b};
        vector<int> zs{p.blank(b)};
        for(char c:path){
            int q=p.adj[zs.back()][find(MOVE,MOVE+4,c)-MOVE];
            swap(b[zs.back()],b[q]);zs.push_back(q);chain.push_back(b);
        }
        mt19937 rng(890201+id*277);
        for(int k=0;k<samples;k++){
            int span=20+rng()%min(93,int(path.size())-19);
            int l=rng()%(path.size()-span+1),r=l+span;
            if(rng()%2)swap(l,r);
            Row a{};Board tar=p.inv(chain[r]);
            for(int i=0;i<49;i++)a.b[i]=tar[chain[l][i]];
            a.z=zs[l];a.expert=find(MOVE,MOVE+4,path[l-(l>r)])-MOVE;
            if(l>r)a.expert^=1;
            a.id=id;a.span=span;a.width=(k%3==0?32:16);a.model=(k%4?5:6);
            p.active=&p.ensemble[a.model];p.early=0;
            for(int m=0;m<4;m++){
                a.len[m]=-1;
                if(p.adj[a.z][m]<0)continue;
                p.force=m;p.left=4096;
                auto ans=p.beam(a.b,a.width,1000,0,256,0,Clock::time_point{},true,a.z);
                a.nodes[m]=ans.expanded;
                a.len[m]=ans.path.size();
                if(!ans.path.empty()){
                    assert(ans.path.front()==MOVE[m]);
                    auto v=a.b;int z=a.z;
                    for(char ch:ans.path){int q=p.adj[z][find(MOVE,MOVE+4,ch)-MOVE];assert(q>=0);swap(v[z],v[q]);z=q;}
                    assert(v==p.goal());
                }
            }
            out.write((char*)&a,sizeof(a));
        }
        cerr<<id<<" "<<out.tellp()<<"\n";
    }
    return !out;
}
