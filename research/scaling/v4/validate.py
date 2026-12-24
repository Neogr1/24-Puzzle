from dev import *
import subprocess
from bench import shallow,replay
for w in (6,7):
    rows=shallow(w)
    more=sample(w,8,0)
    for inputs,duration in [(rows,.045),(more,.36)]:
        seq=''.join(' '.join(map(str,[i,arm,*b]))+'\n'for i,d,b in inputs for arm in [0,1])
        result=subprocess.run(['/tmp/verify4',str(w),str(duration)],input=seq,text=True,capture_output=True,check=True)
        data=list(csv.DictReader(result.stdout.splitlines()))
        assert len(data)==len(inputs)*2
        for (i,d,b),r in zip([row for row in inputs for _ in range(2)],data):
            assert int(r['case'])==i
            if d>=0:assert int(r['lower'])<=d==int(r['length'])
            if int(r['length'])>=0:replay(b,r['path'],w)
        print(w,duration,len(data),'runs, score/hash checks OK')
