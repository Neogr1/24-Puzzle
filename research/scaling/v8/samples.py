from pathlib import Path
s=Path('../v7/v7.cpp').read_text()
s=s[:s.index('    Answer solve(')]+'''
    void collect(const Board& b,string known,int id,mt19937& rng){
        auto end=Clock::now()+chrono::hours(1);
        auto home=goal();
        int L=known.size();
        if(L<80)return;
        if(!replay(b,known))throw logic_error("training");
        Node goalnode{home,uint8_t(n-1)};
        blend=10;mode=1;
        for(int j=0;j<36;j++){
            int side=rng()%2, cut=4+rng()%max(1,L*76/100-5), span=L-cut;
            auto head=side?known.substr(0,cut):string();
            auto tail=side?string():known.substr(L-cut);
            Board a=advance(b,head,false),g=inv(advance(home,tail,true)),rel{};
            for(int i=0;i<n;i++)rel[i]=g[a[i]];
            int z=blank(a),to=rel[z],md=0,live=0,diag=0,far=0;
            for(int i=0;i<n;i++)if(i!=z){
                int d=dist[i][rel[i]];
                md+=d;live+=d>0;diag+=(i/w!=rel[i]/w&&i%w!=rel[i]%w);far+=d*d;
            }
            Node t{rel,uint8_t(z)};
            active=&ensemble[4];int s1=initScore(t,0)-initScore(goalnode,0);
            active=&ensemble[3];int s2=initScore(t,0)-initScore(goalnode,0);
            int variant=rng()%3;
            active=&ensemble[variant==1?3:variant==2?5:4];
            int width=80+rng()%161;
            auto got=beam(rel,width,side?0:1000,0,span+1,0,end,true,z);
            int length=got.path.empty()?0:got.path.size();
            if(length&&!replay(b,head+got.path+tail))throw logic_error("replay");
            cout<<id<<","<<L<<","<<side<<","<<cut<<","<<span<<","<<md<<","<<live<<","<<diag<<","<<far<<","<<s1<<","<<s2<<","<<variant<<","<<width<<","<<length<<","<<got.expanded<<"\\n";
            if(length&&length<span){known=head+got.path+tail;L=known.size();}
        }
    }
};
int main(int argc,char** argv){
    Puzzle p(7);p.tables();p.ensemble.resize(6);
    for(int i=0;i<6;i++)p.load(i,6);
    p.bounded=p.chosen=true;
    int part=stoi(argv[1]),id=0;
    Board b{};int x;string path;
    while(cin>>x){
        b[0]=x;for(int i=1;i<49;i++){cin>>x;b[i]=x;}cin>>path;
        if(id%8==part){mt19937 rng(id+11113);p.collect(b,path,id,rng);}
        id++;
    }
}
'''
s=s.replace('ifstream f(idx==4?', 'ifstream f(idx==5?"mix11_7.txt":idx==4?')
Path('collect.cpp').write_text(s)
