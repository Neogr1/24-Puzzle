from pathlib import Path
s=Path('model.cpp').read_text().replace('        return score;\n    }\n    // Only','''        int ep=0,et=0;
        for(int i=0;i<n;i++)if(i!=z)ep+=extra(i,b[i],z,b),et+=residual[i][b[i]];
        return 10*score+coef*(ep/2)+tile*et;
    }
    // Only''')
s=s.replace('weights6.inc','rank6.inc').replace('weights7.inc','rank7.inc')
s=s.replace('0,1,2,3,5,2,3,5,-2,-4','0,2,4,6,8,10,12,14,16,20').replace('0,1,2,3,5,0,0,0,0,0','0,2,4,6,8,10,12,14,16,20')
s=s.replace('int variant=mix[j%12];','int variant=mode<5?mix[j%12]:0;').replace('int coef=0,tile=0;', 'int coef=0,tile=0,mode=0;').replace('p.coef=','p.mode=arm;p.coef=')
Path('small.cpp').write_text(s)
