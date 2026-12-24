from pathlib import Path
s=Path('pilot.cpp').read_text()
s=s.replace('return a.score+blend*v+(10-blend)*(update(a,c,rank)-a.score);','return a.score+blend*v+(blend==10?0:(10-blend)*(update(a,c,rank)-a.score));')
s=s.replace('    int blend=','    int plan=0; int blend=')
s=s.replace('int(seconds*480)','int(seconds*(plan==4?170:plan==5?700:340))')
s=s.replace('            auto got=beam','''            if(plan!=0){
                static constexpr int strengths2[]={10,10,8,8,10,10,9,9,10,10,7,7};
                blend=strengths2[j%12];
                if(plan==1||plan==4)width=j<2?160:256+j*35;
                if(plan==2)width=64+8*j;
                if(plan==3){width=128+18*j;first=j%2?0:1000;}
                if(plan==6)width=192<<min(j/2,4);
                if(plan==7||plan==8){
                    width=160+30*j;
                    if(j>=2)first=(j%2?1:-1)*(plan==7?3+(j*7)%14:35+(j*17)%70);
                }
            }
            auto got=beam''')
s=s.replace('            auto part=beam','''            blend=step%5?10:7;
            auto part=beam''')
a=s.index('        constexpr int weights[]');b=s.index('        int passes;auto',a)
s=s[:a]+'''        p.blend=10;p.plan=arm;
'''+s[b:]
Path('plans.cpp').write_text(s)
