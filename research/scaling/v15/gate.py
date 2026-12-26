from generate import save
from pathlib import Path
s=Path('momentum.cpp').read_text().replace('decay=mode/10==0?0:mode/10==1?4:mode/10==2?6:7;', 'decay=mode/10%10==3?7:4;')
s=s.replace('if(score-zero>gate)', '''int a=mode/100%10;
                        int steep=(a==1?350:a==2?600:a==3?800:a==4?1050:a==5?600:a==6?700:a==7?850:a==8?800:0);
                        if(a){
                            int penalty=max(0,left-(a==5?90:a==6?40:70))*steep;
                            if(a==7&&early!=5)penalty=0;
                            if(a==8&&early==5)penalty+=12000;
                            gate-=penalty;
                        }
                        if(score-zero>gate)''')
s=s.replace('            int budget=up+neutral;', '''            if(repair&&mode/1000){
                if(mode/1000==1)width=width/2;
                if(mode/1000==2)width=width/4;
                if(mode/1000==3)width=up>155?width/3:width;
                if(mode/1000==4)width=up<125?width/3:width;
            }
            int budget=up+neutral;''')
save(s,'gate')
