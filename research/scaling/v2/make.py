from pathlib import Path
s=Path('../tabu_solver.cpp').read_text()
s=s.replace('for(int t=0;t+2<n;t+=3)','for(int t=0;t+2<n && false;t+=3)')
s=s.replace('int md=0,lc=0,co=0,hole=b[z];','int md=0,lc=0,co=0,hole=b[z];')
s=s.replace('struct Answer{','''int priority(const Board& b,int z,int variant) const {
        int hole=b[z],radial=0,active=0,near=20,md=0,lc=0;
        for(int i=0;i<n;i++)if(i!=z&&b[i]!=i){
            int t=b[i],d=dist[i][t];
            md+=d;
            radial+=dist[t][hole];
            active++;
            near=min(near,dist[i][z]);
        }
        for(int i=0;i<w;i++){
            int a[7],c[7],na=0,nc=0;
            for(int j=0;j<w;j++){
                int x=i*w+j,t=b[x];if(x!=z&&t/w==i)a[na++]=t%w;
                x=j*w+i;t=b[x];if(x!=z&&t%w==i)c[nc++]=t/w;
            }
            lc+=lis(a,na)+lis(c,nc);
        }
        int base=100*md+180*lc;
        switch(variant){
          case 0:return base+100*active+100*near;
          case 1:return base+22*radial+100*near;
          case 2:return base+40*radial+140*near;
          case 3:return base+12*radial+40*active+70*near;
          case 4:return base+70*near;
          default:return base+8*radial+40*near;
        }
    }
    struct Answer{''')
s=s.replace('unordered_set<uint64_t> visited;','vector<uint64_t> visited(1<<18,0);').replace('if(tabu)visited.reserve(width*32);','')
s=s.replace('if(tabu)visited.insert(hash(a.b,a.z)^(side?mask:0));','if(tabu){auto key=hash(a.b,a.z)^(side?mask:0);visited[key&(visited.size()-1)]=key;}').replace('if(tabu&&visited.contains(c.hash^(side?mask:0)))continue;', 'auto key=c.hash^(side?mask:0);if(tabu&&visited[key&(visited.size()-1)]==key)continue;')
a=s.index('                    auto e=eval');b=s.index('                    slots[slot]',a)
s=s[:a]+'''                    c.score=priority(c.b,c.z,rank);
'''+s[b:]
a=s.index('        // Equal width');b=s.index('        return ans;',a)
s=s[:a]+'''        for(int j=0;j<32;j++){
            if(Clock::now()>=end||(!ans.path.empty()&&int(ans.path.size())==lb))break;
            int up=ans.path.empty()?1000:int(ans.path.size());
            int width=64<<min(j/2,5);
            int variant=arm;
            auto got=beam(b,width,j%2?0:1000,0,up,variant,end,true);
            ++passes;ans.expanded+=got.expanded;
            if(!got.path.empty())ans.path=move(got.path);
        }
'''+s[b:]
Path('radial.cpp').write_text('\n'.join(x.rstrip() for x in s.split('\n')))
