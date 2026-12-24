from pathlib import Path
s=Path('multi.cpp').read_text()
s=s.replace('    int priority(',Path('edge.inc').read_text()+'    int priority(')
s=s.replace('score+=cost[rank][i][b[i]];', 'score+=cost[rank][i][b[i]];')
s=s.replace('        return score;\n    }\n\n    // Only', '''        int ep=0,et=0;
        for(int i=0;i<n;i++)if(i!=z)ep+=extra(i,b[i],z,b),et+=residual[i][b[i]];
        return 10*score+coef*(ep/2)+tile*et;
    }

    // Only''')
s=s.replace('int score=a.score+f.lc*change','int score=f.lc*change')
s=s.replace('        return score;\n    }\n    struct Answer','''        int diff=tile*(residual[z][t]-residual[q][t]);
        if(coef)diff+=coef*(extra(z,t,q,c.b)-extra(q,t,z,a.b));
        return a.score+10*score+diff;
    }
    struct Answer''')
s=s.replace('Puzzle p(w);','Puzzle p(w);p.tables();')
s=s.replace('int passes;auto ans=p.solve(b,arm,','''p.coef=(int[]){0,1,2,3,5,2,3,5,-2,-4}[arm];
        p.tile=(int[]){0,1,2,3,5,0,0,0,0,0}[arm];
        int passes;auto ans=p.solve(b,5,''')
s=s.replace('arm>=int(size(Puzzle::styles))','arm>=10')
Path('model.cpp').write_text(s)
