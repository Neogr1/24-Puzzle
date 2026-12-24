from pathlib import Path
s=Path('solver.cpp').read_text()
s=s.replace('ifstream f((idx?', 'ifstream f((idx>=2?string("refined/"):string())+(idx%2?').replace('to_string(idx)+"_"','to_string(idx%2)+"_"')
s=s.replace('p.ensemble.resize(2);for(int i=0;i<2;i++)','p.ensemble.resize(4);for(int i=0;i<4;i++)').replace('int blend=0','int blend=0')
s=s.replace('active=&ensemble[policy];','''active=&ensemble[policy==0?1:policy==2&&step%2?1:3];
            if(policy==4||policy==6)blend=10;''')
s=s.replace('active=&ensemble[0];','''int model=policy==0?0:policy==2&&j%2?0:2;
            if(policy==3&&j%4>=2)model=3;
            if(policy==4||policy==6)blend=10;
            if(policy==5||policy==6)width=96+j*19;
            if(policy==7){width=192+j*31;first=j%2?0:1000;}
            active=&ensemble[model];''')
s=s.replace('arm>=2','arm>=8')
Path('student.cpp').write_text(s)
