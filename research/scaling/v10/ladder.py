from common import *
s=Path('race.cpp').read_text()
s=s.replace('if(model==5&&option<100)model=7;', '''int mix=option/10;
            if(model==5&&(mix==0||(mix==1&&round%3==0)||(mix==2&&round%3==2)))model=7;''')
s=s.replace('            int fast=option%10;', '            int fast=0;')
i=s.index('            int budget=up+neutral;')
s=s[:i]+'''            if(repair){
                int pattern=option%10;
                int shift=round%3;
                if(pattern==1)width=max(48,width/5);
                if(pattern==2)width=max(48,width/3);
                if(pattern==3&&shift==0)width=max(48,width/5);
                if(pattern==4&&shift!=2)width=max(48,width/5);
                if(pattern==5&&shift==2)width=max(48,width/5);
                if(pattern==6&&shift!=0)width=max(48,width/5);
                if(pattern==7)width=max(48,width/(shift==0?5:shift==1?2:1));
                if(pattern==8)width=max(48,width/(shift==0?1:shift==1?2:5));
                if(pattern==9&&j>48)width=max(48,width/5);
            }
''' +s[i:]
s=s[:s.index('            int fast=0;')]+s[s.index('            if(int(keys.size())>width)'):]
Path('ladder.cpp').write_text(s)
