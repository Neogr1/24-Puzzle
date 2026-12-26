from pathlib import Path
s=Path('limit.cpp').read_text().replace('early=option/1000;', '''early=(option/1000)%10;
        int cadence=option/10000;''')
s=s.replace('p.option>9999','p.option>999999')
s=s.replace('if(plan==15)active=', '''if(cadence==1)width=80+(j%8)*31;
                if(cadence==2)width=144+(j%7)*50;
                if(cadence==3)width=240+(j%9)*133;
                if(cadence==4)width=80+(j%10)*16+min(j*4,768);
                if(cadence==5)width=96+(1<<(j%6))*35;
                if(cadence==6)width=128+(j%8)*86+min(500,stall*32);
                if(cadence==7)width=128+(j%8)*100+(j%5==0?512:0);
                if(cadence==8&&j%5==0)active=&ensemble[5];
                if(cadence==9&&j%2==0)active=&ensemble[5];
                if(plan==15)active=''')
Path('schedule.cpp').write_text(s)
