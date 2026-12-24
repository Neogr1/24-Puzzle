"""Counterfactual for plan 13, keep restart count, width and tie policy constant."""
from run import *
s=Path('trace.cpp').read_text().replace('if(j%2)lhs=cut;else rhs=cut;', 'cut=0;lhs=rhs=0;').replace('first=lhs?0:1000;', 'first=j%2?0:1000;')
Path('control.cpp').write_text(s)
subprocess.run(['g++','-O3','-march=native','-std=c++20','control.cpp','-o','/tmp/control7'],check=True)
states,d=read(7,'next')
with open('control.csv','w')as f:
    print('case,plan,step,before,after,changed,cut,expanded',file=f)
    for i,b in list(states.items())[:24]:
        seq=' '.join(map(str,[i,1,*b]))+'\n'
        res=subprocess.run(['/tmp/control7','7','30','13'],text=True,capture_output=True,input=seq,check=True)
        r=list(csv.DictReader(res.stdout.splitlines()))[0]
        check(b,r['path'],7)
        assert int(r['passes'])==24
        for line in res.stderr.splitlines():
            if line.startswith('step,'):print(i,113,line[5:],sep=',',file=f)
