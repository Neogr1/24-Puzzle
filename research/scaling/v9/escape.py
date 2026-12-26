exec(open('adapt.py').read().split("s=s.replace('            if(int(keys")[0])
s=s.replace('string champion;', '''string champion;
        int stuck=0,escape=0;
        mt19937 drift(99651);''')
s=s.replace('            if(!champion.empty()&&(stall>=', '''            if(stuck>=48&&!escape){
                escape=option%3==0?48:option%3==1?12:24;stuck=0;
                ans.path=champion;
            }
            if(!escape&&!champion.empty()&&(stall>=''')
s=s.replace('            auto got=beam(rel,width,first,0,budget,variant,end,true,z);','''            if(escape&&repair){
                int rule=(option-1)/3;
                int slack=rule==0?4:rule==1?8:rule==2?12:rule==3?6:rule==4?10:4;
                if(rule==5)active=&ensemble[3];
                if(rule==3||rule==4)width=80+int(drift()%260);
                int cap=int(champion.size())-lhs-rhs;
                budget=1+min(up+slack/2,cap+slack*(escape>6));
                if(escape<=3)budget=cap;
                --escape;
            }
            auto got=beam(rel,width,first,0,budget,variant,end,true,z);''')
s=s.replace('stall++;','stall++;stuck++;')
s=s.replace('stall=0;shelf.clear();','stall=stuck=escape=0;shelf.clear();')
Path('escape.cpp').write_text(s)
