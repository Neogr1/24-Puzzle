from pathlib import Path
s=Path('trial.cpp').read_text()
a=s.index('        // Disjoint');b=s.index('    Board goal',a)
s=s[:a]+'    }\n'+s[b:]
a=s.index('    int pdb(');b=s.index('    struct Eval',a)
s=s[:a]+s[b:]
s=s.replace('max({md+2*lc,pdb(pos,z,hole,false),pdb(pos,z,hole,true)})','md+2*lc')
s=s.replace('    Answer solve(',Path('polish.inc').read_text()+'    Answer solve(')
s=s.replace('int width=64<<min(j/2,5);','''if(!ans.path.empty()&&Clock::now()>=end-chrono::milliseconds(int(seconds*480)))break;
            int width=96<<min(j/2,4);''').replace('int variant=arm;', 'int variant=j%4<2?2:1;')
s=s.replace('        return ans;\n    }\n};','''        if(!ans.path.empty()&&arm==1)polish(b,ans,end,passes);
        return ans;
    }
};''')
s=s.replace('arm>5','arm>1')
s=s.replace('auto start=Clock::now();int passes;', 'auto start=Clock::now();int passes;')
s=s.replace('int lower=max(p.eval','auto start=Clock::now();int lower=max(p.eval').replace('auto start=Clock::now();int passes;', 'int passes;')
Path('window.cpp').write_text(s)
