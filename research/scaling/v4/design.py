from pathlib import Path
s=Path('../v3/fast.cpp').read_text()
s=s.replace('int cost[8][MAX][MAX];','''struct Style{int md,active,diag,square,axis,edge,lc,co,join,tilt;};
    static constexpr Style styles[]={
        {100,0,0,0,0,0,180,3,0,0},
        {100,35,0,0,0,0,180,4,0,0},
        {100,60,0,0,0,0,180,4,0,0},
        {100,45,45,0,0,0,180,4,0,0},
        {100,55,65,5,0,0,180,4,0,0},
        {100,40,40,0,10,0,130,1,0,0},
        {100,60,60,0,10,0,90,0,0,0},
        {100,35,40,0,12,0,65,0,20,0},
        {100,55,60,0,15,0,90,1,15,0},
        {100,55,65,5,0,0,90,0,0,0},
        {100,45,45,0,8,0,60,0,0,4},
        {100,45,45,0,8,0,60,0,0,-4},
        {100,45,45,0,8,12,80,0,0,0},
        {100,60,60,0,8,0,60,0,0,0},
        {100,50,50,0,12,0,30,0,0,0},
        {100,60,60,0,0,0,75,0,0,0},
        {100,60,60,0,6,0,40,0,-15,0},
        {100,55,55,0,5,0,90,0,0,0}
    };
    int cost[size(styles)][MAX][MAX];''')
a=s.index('            for(int r=0;r<8;');b=s.index('\n        }\n    }',a)
s=s[:a]+'''            int x=abs(i/w-t/w),y=abs(i%w-t%w);
            int edge=(i/w==0||i/w==w-1)+(i%w==0||i%w==w-1);
            for(int r=0;r<int(size(styles));r++){
                auto f=styles[r];
                cost[r][i][t]=f.md*d-f.active*(d>0)-f.diag*diag+f.square*d*d
                    +f.axis*(x*x+y*y)+f.edge*edge*(d>0)+f.tilt*d*dist[t][n-1];
            }'''+s[b:]
a=s.index('    int priority');b=s.index('    // Only the line',a)
s=s[:a]+'''    int priority(const Board& b,int z,int rank) const {
        auto f=styles[rank];
        int score=0;
        for(int i=0;i<n;i++)if(i!=z){
            score+=cost[rank][i][b[i]];
            for(int q:adj[i])if(q>i&&q!=z)
                score+=f.co*(dist[b[i]][b[q]]-1)-f.join*(i!=b[i]&&q!=b[q]);
        }
        for(int j=0;j<w;j++)score+=f.lc*(line(b,z,j*w,true)+line(b,z,j,false));
        return score;
    }
'''+s[b:]
a=s.index('        int co=0;',s.index('    int update'));b=s.index('    struct Answer',a)
s=s[:a]+'''        auto f=styles[rank];
        int score=a.score+f.lc*change+cost[rank][z][t]-cost[rank][q][t];
        if(f.co||f.join){
            for(int p:adj[q])if(p>=0&&p!=z)score-=f.co*(dist[t][a.b[p]]-1)-f.join*(q!=t&&a.b[p]!=p);
            for(int p:adj[z])if(p>=0&&p!=q)score+=f.co*(dist[t][c.b[p]]-1)-f.join*(z!=t&&c.b[p]!=p);
        }
        return score;
    }
'''+s[b:]
s=s.replace('int variant=arm==0?(j%4<2?2:1):mix[j%12];','int variant=arm==0?mix[j%12]:arm;').replace('arm>1)','arm>=int(size(Puzzle::styles)))')
s=s.replace('if(!ans.path.empty())polish','if(!ans.path.empty()&&int(ans.path.size())>lb)polish')
Path('engine.cpp').write_text(s)
