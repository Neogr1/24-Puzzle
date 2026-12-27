from pathlib import Path
s=Path('teacher.h').read_text().replace('int force=-1;', '''int stop=-1,avoid=-1;
    Node edge[2]{};
    mt19937 sample;
    bool ready=false;''').replace('if(depth==0&&m!=force)continue;','if(depth==0&&m==avoid)continue;')
s=s.replace('                nth_element(keys.begin(),keys.begin()+width,keys.end(),cmp);','''                if(depth==stop){
                    sort(keys.begin(),keys.end(),cmp);
                    int gap=min(width/2,int(keys.size())-width);
                    int pick[2]={width-1-int(sample()%gap),width+int(sample()%gap)};
                    for(int i=0;i<2;i++){
                        auto& e=moves[keys[pick[i]].index];
                        materialize(edge[i],cur[e.parent],e,side);
                    }
                    ready=true;
                    return out;
                }
                nth_element(keys.begin(),keys.begin()+width,keys.end(),cmp);''')
Path('border.h').write_text(s)
s=Path('collect.cpp').read_text().replace('teacher.h','border.h').replace('roll19-','border19-').replace('890201+id','3072+id').replace('int span=20+rng()%min(93,int(path.size())-19);','int span=48+rng()%min(65,int(path.size())-47);')
a=s.index('            for(int m=0;m<4;m++){')
b=s.index('            out.write',a)
s=s[:a]+'''            p.ready=false;p.sample.seed(rng());p.stop=8+rng()%16;
            p.avoid=-1;p.left=4096;
            p.beam(a.b,64,1000,0,256,0,Clock::time_point{},true,a.z);
            if(!p.ready)continue;
            p.stop=-1;
            for(int t=0;t<2;t++){
                auto& e=p.edge[t];p.avoid=e.prev[0]^1;
                p.left=4096;
                auto ans=p.beam(e.b,24,1000,0,256,0,Clock::time_point{},true,e.z);
                a.b=e.b;a.z=e.z;a.len[0]=ans.path.size();
                a.nodes[0]=ans.expanded;a.width=24;
                if(!ans.path.empty()){
                    auto v=e.b;int z=e.z;
                    for(char ch:ans.path){int q=p.adj[z][find(MOVE,MOVE+4,ch)-MOVE];assert(q>=0);swap(v[z],v[q]);z=q;}
                    assert(v==p.goal());
                }
                out.write((char*)&a,sizeof(a));
            }
'''+s[s.index('\n',b):]
Path('border.cpp').write_text(s)
