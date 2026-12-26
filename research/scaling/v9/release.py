from fast import fast,Path
s=Path('splice.cpp').read_text().replace('48-puzzle v8','48-puzzle v9')
def block(a,b,t):
    global s
    i=s.index(a)
    s=s[:i]+t+s[s.index(b,i):]
block('                        if(false&&early','                        if(c.score-zero','')
block('        unordered_set<uint64_t> tried;', '        int stall=', '')
block('            int rule=option%10;', '            active=&ensemble[model];','''            if(model==4)model=6;
''')
block('                if(tactic>=3','                head=ans.path', '''                // Every third block leaves the opposite end free, as in v8.
                if(up>90&&round%3!=0){
                    mt19937_64 dice(312+j);
                    int extra=min(up-cut-30,int(dice()%80));
                    if(lhs)rhs=extra;else lhs=extra;
                }
''')
block('                if(tactic==1','                width=144','')
block('            if(repair&&method){','            auto got=beam(rel','')
s=s.replace('string head,tail;mt19937_64 dice(312+j);','string head,tail;').replace('j<(method?3600:1200)','j<1200')
s=s.replace('idx==7?"dist6.txt":','').replace('resize(8);for(int i:{3,4,5,6,7})','resize(7);for(int i:{3,4,5,6})')
s=s.replace('p.option<1||p.option>99','p.option!=63')
s=s.replace('int cycle=11;', 'constexpr int cycle=11;')
Path('v9.cpp').write_text(fast(s))
