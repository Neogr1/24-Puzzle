from common import *
def refine(s):
    s=s.replace('        for(int step=0;step<4000','''        mt19937 local(738113);
        for(int step=0;step<4000''')
    s=s.replace('            int span=min(len,24+', '''            int kind=option%10;
            int span=min(len,24+''')
    s=s.replace('            Board rel{};', '''            if(kind==2)span=min(len,50+int(rng()%120));
            if(kind==3)span=min(len,18+int(rng()%55));
            if(kind>=4)span=min(len,32+int(rng()%130));
            Board rel{};''',1)
    s=s.replace('                if(slack>best)', '''                if(kind>=4){
                    Node trial{r,uint8_t(zs[i])};
                    active=&ensemble[5];
                    int raw=initScore(trial,0);
                    if(kind==4||kind==5)slack=-raw/1000+int(local()%40);
                    if(kind==6||kind==7)slack=-raw/1000+md*4+int(local()%50);
                    if(kind==8)slack=-raw/1000+md*7+int(local()%42);
                }
                if(slack>best)''')
    s=s.replace('            auto part=beam(rel,width', '''            if(kind){
                if(step%3!=0)active=&ensemble[step%3==1?5:6];
                if(kind==5||kind==7)first=step%2?0:1000;
                early=step%4==3?4:5;
                if(option>=10)width=64+(step%6)*48;
            }
            auto part=beam(rel,width''')
    return s
def seed(s):
    s=s.replace('    Answer solve(', '    string seed;\n    Answer solve(')
    i=s.index('        mt19937 rng(73812)')
    j=s.index('        return ans;\n    }\n};',i)
    s=s[:i]+'''        ans.path=seed;
        if(!replay(b,seed))throw logic_error("seed");
        auto end=Clock::now()+chrono::duration_cast<Clock::duration>(chrono::duration<double>(seconds));
        early=5;polish(b,ans,end,passes);
'''+s[j:]
    return s.replace('if(!p.valid(b)', 'cin>>p.seed;if(!p.valid(b)')
if __name__=='__main__':Path('refine.cpp').write_text(seed(refine(instrument(v9))))
