from pathlib import Path
s=Path('fast.cpp').read_text()
s=s.replace('int scheme=option%10;', '''int plan=option;
            int scheme=plan?4:0;''').replace('int elite=option/10;', 'int elite=0;')
s=s.replace('bool repair=scheme&&j>=4&&up<1000&&(j%4!=0||scheme==4);','''bool repair=scheme&&j>=(plan==2?2:plan==3?8:4)&&up<1000;
            bool neutral=plan==4||plan==5||plan==6||plan==12||plan==13;
            neutral=repair&&neutral&&(plan==4||j%3!=0);
            if(repair&&plan==7&&j%5==0)repair=false;''')
s=s.replace('cut=min(cut,max(0,up-20));','''if(plan==8)cut=6+rng()%max(1,up*3/10);
                if(plan==9)cut=up/3+rng()%max(1,up/2);
                if(plan==10)cut=6+rng()%max(1,up*8/10);
                cut=min(cut,max(0,up-20));''')
s=s.replace('if(elite==1)first','''if(plan==6||plan==11)width=128+j*12;
                if(plan==12)width=320+j*68;
                if(plan==13||plan==14)width=144+(j%9)*85;
                if(plan==15)active=&ensemble[3];
                if(elite==1)first''')
s=s.replace('beam(rel,width,first,0,up,variant,end,true,z);','beam(rel,width,first,0,up+neutral,variant,end,true,z);')
s=s.replace('if(!got.path.empty())ans.path=move(got.path);','''if(!got.path.empty())ans.path=move(got.path);''')
s=s.replace('int(seconds*340)','int(seconds*(option==16?120:option==17?520:340))')
Path('zip.cpp').write_text(s)
