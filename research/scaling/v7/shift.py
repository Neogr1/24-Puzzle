from pathlib import Path
s=Path('fast.cpp').read_text()
s=s.replace('int arg=106;', 'int focus=p.option/100;p.option%=100;int arg=106;')
s=s.replace('    cerr<<"setup seconds=', '''    if(focus){
        auto& a=p.ensemble[4];auto& b=p.ensemble[3];
        for(int i=0;i<p.n;i++)for(int j=0;j<p.n;j++){
            int d=p.dist[i][j];
            if(focus<=4)a.single[i][j]+=d*(focus==1?-160:focus==2?-80:focus==3?80:200);
            if(focus==5||focus==6)a.single[i][j]+=(i==j)*(focus==5?400:-400);
            if(focus==7||focus==8)a.single[i][j]+=(d*d)*(focus==7?14:-14);
        }
        auto blend=[&](auto& x,auto y,int sel){
            if(focus==9||focus==10)x+=(y-x)/(focus==9?2:-2);
            if(focus==11||focus==12){if(sel==1)x+=x/(focus==11?2:-2);}
            if(focus==13||focus==14){if(sel==2)x+=x/(focus==13?2:-2);}
        };
        for(int i=0;i<p.n;i++)for(int t=0;t<p.n;t++){
            blend(a.single[i][t],b.single[i][t],0);
            for(int m=0;m<4;m++)for(int u=0;u<p.n;u++)blend(a.pairCost[i][m][t][u],b.pairCost[i][m][t][u],1);
        }
        for(int i=0;i<10000;i++)blend(a.square[i],b.square[i],2);
    }
    cerr<<"setup seconds=''')
Path('shift.cpp').write_text(s)
