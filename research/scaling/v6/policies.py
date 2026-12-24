from pathlib import Path
s=Path('search.cpp').read_text()
s=s.replace('uint32_t trace;','int noise=0;uint32_t trace;').replace('{255,255},UINT32_MAX','{255,255},0,UINT32_MAX')
s=s.replace('int experiment=0;', 'int experiment=0,noise=0;')
s=s.replace('slots[slot]=int(next.size());','''if(noise)c.noise=int(c.hash>>48)*noise/65536;
                    slots[slot]=int(next.size());''')
s=s.replace('a.score!=b.score?a.score<b.score','a.score+a.noise!=b.score+b.noise?a.score+a.noise<b.score+b.noise')
s=s.replace('mt19937 rng(131);','noise=0;mt19937 rng(131);')
s=s.replace('active=&ensemble[model];','''int plan=experiment/10;
            int period=0;
            if(plan==1){width=96+j*11;}
            if(plan==2){width=384+j*120;}
            if(plan==3&&j>1){noise=5000+j%4*3500;width=128+j*16;}
            if(plan==4&&j>1){period=8+(j*19)%47;first=j%2?period:0;}
            if(plan==5&&j>1){width=144+j*19;first=j%2?0:1000;noise=6000+j%4*3500;}
            if(plan==6&&j>1){width=128+j*18;first=(j%2?-1:1)*(10+j*43%165);}
            if(plan==7&&j>1){width=144+j*20;first=(j%2?-1:1)*(10+j*43%155);if(j%3==1)model=3;}
            if(plan==8&&j>1){width=144+j*20;first=(j%2?-1:1)*(10+j*43%155);if(j%3==1)model=2;}
            active=&ensemble[model];''').replace('auto got=beam(b,width,first,0','auto got=beam(b,width,first,period')
Path('search.cpp').write_text(s)
