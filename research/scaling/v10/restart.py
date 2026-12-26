from common import *
s=instrument(v9)
s=s.replace('for(int j=0;j<1200;j++){','''int turn=0;int cycleCount=0;
        int style=option%10;
        int trigger=option/10;
        int nextLimit=trigger==1?48:trigger==2?96:trigger==3?192:72;
        uint64_t ceiling=trigger==4?2200000:trigger==5?4200000:UINT64_MAX;
        for(int j=0;j<3200;j++){
            if(!champion.empty()&&j>=4&&((trigger<4&&j-turn>=nextLimit)||(ans.expanded>=ceiling&&trigger>=4))){
                turn=j;cycleCount++;stall=0;
                ans.path=champion;
                rng.seed(912473+274*(cycleCount-1));pick.seed(7129753+3029*(cycleCount-1));jump.seed(882+cycleCount-1);
                if(trigger>=4)ceiling+=trigger==4?2200000:4200000;
            }''')
s=s.replace('int round=j/24;', 'int round=(j-turn)/24+cycleCount*2;')
s=s.replace('if(model==4)model=6;','if(model==4&&(!cycleCount||style==1))model=6;')
s=s.replace('if(up>90&&round%3!=0)','if(up>90&&round%3!=0&&(!cycleCount||style==1||(style==3&&cycleCount%2==0)))')
s=s.replace('width=144+(j%9)*85;', '''width=144+(j%9)*85;
                if(cycleCount&&style==4)width=240+(j%9)*130;
                if(cycleCount&&style==5)width=144+(j%7)*50;
                if(cycleCount&&style==6)early=5;''')
s=s.replace('int(seconds*(100))','int(seconds*15)')
Path('restart.cpp').write_text(s)
