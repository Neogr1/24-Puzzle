from pilot5 import *
from pathlib import Path
for w in (6,7):
    for part in ('lut','phase1_'):
        name=part+str(w)+'.txt'
        a=list(map(int,Path(name).read_text().split()));b=list(map(int,Path('refined',name).read_text().split()))
        assert len(a)==len(b)
        for i,k in enumerate([.5,1.5,2]):
            path=Path('interp'+str(i));path.mkdir(exist_ok=True)
            (path/name).write_text(' '.join(str(round(x+(y-x)*k))for x,y in zip(a,b))+'\n')
s=Path('student.cpp').read_text().replace('idx>=2?string("refined/"):string()', 'idx<2?string():idx<4?string("refined/"):"interp"+to_string(idx/2-2)+"/"')
s=s.replace('p.ensemble.resize(4);for(int i=0;i<4;i++)','p.ensemble.resize(10);for(int i=0;i<10;i++)')
s=s.replace('int model=policy==0?0:policy==2&&j%2?0:2;', 'int model=policy==0?0:policy==2&&j%2?0:policy>=8?4+(policy-8)*2:2;')
s=s.replace('active=&ensemble[policy==0?1:policy==2&&step%2?1:3];','active=&ensemble[policy>=8?5+(policy-8)*2:policy==0?1:policy==2&&step%2?1:3];').replace('arm>=8','arm>=11')
Path('interp.cpp').write_text(s)
