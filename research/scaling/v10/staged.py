from common import *
s=Path('race.cpp').read_text()
s=s.replace('int option=0,early=0;', 'int option=0,early=0,focus=0;')
s=s.replace('int fast=option%10;', 'int fast=focus;').replace('&&((option/10)%10!=1||startZ>=0)','').replace('int minKeep=(option/10)%10==2?width/5:16;', 'int minKeep=width/5;')
s=s.replace('if(model==5&&option<100)model=7;', '''// Each run has one shared incumbent, including when changing evaluator.
            int phase=option%10;
            bool start=phase==0||j>=(phase==1?24:phase==2?48:phase==3?96:phase==4?144:phase==5?240:72);
            if(phase==6)start=(round%3==2);
            if(phase==7)start=(round%3!=0);
            if(phase==8)start=(round%3==0);
            if(phase==9)start=stall>=5;
            if(start&&model==5&&option<100)model=7;
            focus=start?(option/10)%10:0;''')
Path('staged.cpp').write_text(s)
