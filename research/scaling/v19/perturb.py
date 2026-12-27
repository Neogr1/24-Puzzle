from pathlib import Path
src=Path('collect.cpp').read_text()
src=src.replace('"/tmp/roll19-"','"/tmp/extra19-"').replace('890201+id','880173+id')
src=src.replace('int span=20+rng()%min(93,int(path.size())-19);','int span=24+rng()%min(60,int(path.size())-23);')
src=src.replace('for(int m=0;m<4;m++){','''// Explore nearby states outside the archived trajectory.
            int prev=-1;
            int steps=4+rng()%15;
            for(int j=0;j<steps;j++){
                int best=INT32_MAX,move=-1;
                for(int m=0;m<4;m++){
                    int q=p.adj[a.z][m];if(q<0||m==(prev^1))continue;
                    int v=a.b[q],cost=int(rng()%9)+2*(p.dist[a.z][v]-p.dist[q][v]);
                    if(cost<best)best=cost,move=m;
                }
                int q=p.adj[a.z][move];swap(a.b[a.z],a.b[q]);a.z=q;prev=move;
            }
            a.expert=prev^1;
            for(int m=0;m<4;m++){''')
Path('extra.cpp').write_text(src)
