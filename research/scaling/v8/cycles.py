from pathlib import Path
s=Path('speed.cpp').read_text()
s=s.replace('int choice=option%10,walk=(option/10)%10,ranker=(option/100)%10;early=(option/1000)%10;', '''int choice=1,walk=2,ranker=1;
        int cycle=option;
        early=5;''')
s=s.replace('int cadence=option/10000;', 'int cadence=0;')
s=s.replace('j<240;j++','j<1200;j++')
s=s.replace('            if(!champion.empty()&&(stall', '''            int round=j/24;
            // Rotate cutoff/model combinations after each block of repairs.
            static constexpr int cutoffs[]={5,4,8,5,3,7};
            early=(cycle==1||cycle==2||cycle==3)?5:cutoffs[round%6];
            if(cycle==2||cycle==5)cadence=2;
            if(cycle==3||cycle==6)cadence=1;
            if(cycle>=7){
                ranker=(round%3==1)?0:1;
                choice=(round%3==1)?0:1;
                if(cycle==8)cadence=2;
                if(cycle==9)cadence=1;
                if(cycle==10)cadence=round%3;
                if(cycle==11)walk=(round%3==2)?6:2;
                if(cycle==12)early=(round%3==0)?5:4;
            }
            if(!champion.empty()&&(stall''')
Path('cycles.cpp').write_text(s)
