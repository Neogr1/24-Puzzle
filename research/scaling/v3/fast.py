from pathlib import Path
s=Path('probe.cpp').read_text()
s=s.replace('    vector<Group> db;', '    int cost[8][MAX][MAX];')
s=s.replace('        group.fill(-1);','''        for(int i=0;i<n;i++)for(int t=0;t<n;t++){
            int d=dist[i][t],diag=(i/w!=t/w&&i%w!=t%w);
            for(int r=0;r<8;r++){
                int penalty[]={0,35,60,0,0,0,45,55};
                cost[r][i][t]=100*d-penalty[r]*(d>0)-(r==6?45:r==7?65:0)*diag+(r==7?5*d*d:0);
            }
        }''')
s=s.replace('    struct Answer',Path('delta.inc').read_text()+'    struct Answer')
s=s.replace('        vector<Node> cur', '''        root.score=priority(b,root.z,rank);root.hash=hash(b,root.z);
        vector<Node> cur''')
s=s.replace('a.z=z;}', 'a.z=z;a.score=priority(a.b,z,rank);a.hash=hash(a.b,z);}')
s=s.replace('auto key=hash(a.b,a.z)','auto key=a.hash')
s=s.replace('c.hash=hash(c.b,c.z);','''int z=a.z,t=a.b[q],h=a.b[z];
                    c.hash=a.hash^zob[z][z]^zob[q][q]^zob[z][h]^zob[q][t]^zob[z][t]^zob[q][h];''')
s=s.replace('c.score=priority(c.b,c.z,rank);','''c.score=update(a,c,rank);
#ifdef VERIFY
                    if(c.score!=priority(c.b,c.z,rank)||c.hash!=hash(c.b,c.z))throw logic_error("delta");
#endif''')
a=s.index('            int variant=');b=s.index('            ++passes;',a)
s=s[:a]+'''            const int mix[]={7,7,2,2,6,6,1,1,7,7,2,2};
            int variant=arm==0?(j%4<2?2:1):mix[j%12];
            auto got=beam(b,width,j%2?0:1000,0,up,variant,end,true);
'''+s[b:]
s=s.replace('arm>13','arm>1')
s=s.replace('p.db.size()','0')
Path('fast.cpp').write_text(s)
