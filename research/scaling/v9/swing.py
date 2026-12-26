exec(open('adapt.py').read().split("s=s.replace('            if(int(keys")[0])
s=s.replace('mt19937 pick(183023);','mt19937 pick(183023),coin(87620);')
i=s.index('            if(repair){'); k=s.index('            int budget=',i)
s=s[:i]+'''            int way=j%2;
            int rule=option%10;
            if(rule==1)way^=1;
            if(rule==2||rule>=5)way=coin()%2;
            if(rule==3)way^=round%2;
            if(rule==4)way^=(j/2)%2;
'''+s[i:k].replace('j%2','way')+s[k:]
s=s.replace('            auto got=beam(rel,width,first,0,budget', '''            if(repair){
                int extra=rule==5?2:rule==6?4:rule==7?6:rule==8?8:0;
                if(rule>=5)budget=min(up+extra+1,int(champion.size())+extra+1-lhs-rhs);
                if(option>=10)width=60+coin()%340;
                if(option>=20)width+=180;
            }
            auto got=beam(rel,width,first,0,budget''')
Path('swing.cpp').write_text(s)
