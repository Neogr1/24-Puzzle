from common import *
s=Path('race.cpp').read_text()
i=s.index('            int fast=option')
s=s[:i]+s[s.index('            if(int(keys.size())>width)',i):]
s=s.replace('if(model==5&&option<100)model=7;', '''if(model==5&&option<100)model=7;
            int scheme=option%10;
            int block=(option/10)%10;
            if(block&&round%3==2)model=5;''')
s=s.replace('            int budget=up+neutral;', '''            if(repair){
                // Rapid initial retries, then broad sweeps from a short incumbent.
                int level=scheme==1?16:scheme==2?32:scheme==3?64:scheme==4?128:scheme==5?256:scheme==6?32:scheme==7?64:96;
                if(j<level){
                    if(scheme==6||scheme==7)width=96+((j*37)%210);
                    else width=100+(j%7)*48;
                    if(scheme==8)early=4;
                }else if(block==1)width=224+(j%9)*110;
                if(block==2&&j>=level)early=(round%2)?5:8;
            }
            int budget=up+neutral;''')
Path('rush.cpp').write_text(s)
