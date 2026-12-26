exec(open('adapt.py').read().split("s=s.replace('            if(int(keys")[0])
s=s.replace('idx==5?', 'idx==6?"dist7.txt":idx==7?"dist6.txt":idx==5?').replace('p.ensemble.resize(6);for(int i:{3,4,5})','p.ensemble.resize(8);for(int i:{3,4,5,6,7})')
s=s.replace('active==&ensemble[5]?7850:7900','active!=&ensemble[4]?7850:7900')
s=s.replace('            active=&ensemble[model];','''            int rule=option%10;
            if(rule==1&&model==5)model=6;
            if(rule==2&&model==5)model=7;
            if(rule==3&&model==4)model=6;
            if(rule==4&&model==4)model=7;
            if(rule==5&&round%3==0)model=6;
            if(rule==6&&round%3==0)model=7;
            if(rule==7&&round%3==2)model=6;
            if(rule==8&&round%3==2)model=7;
            if(rule==9)model=round%3==0?6:round%3==1?7:5;
            active=&ensemble[model];''')
s=s.replace('if(c.score-zero>bound+max(tol,16000-left*800))continue;', '''int gate=bound+max(tol,16000-left*800);
                        if(option>=10&&early<6&&left>=25){
                            gate-=max(0,left-80)*300+9000;
                        }
                        if(c.score-zero>gate)continue;''')
Path('cascade.cpp').write_text(s)
