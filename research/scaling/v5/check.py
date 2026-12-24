from data import *
from bench import shallow,replay
import subprocess
for w in (6,7):
    for inputs,duration in [(shallow(w),.03),(synthetic(w,8,6117),.20)]:
        seq=''.join(' '.join(map(str,[i,arm,*b]))+'\n'for i,d,b in inputs for arm in [0,1])
        result=subprocess.run(['/tmp/check5',str(w),str(duration)],input=seq,text=True,capture_output=True,check=True)
        rows=list(csv.DictReader(result.stdout.splitlines()))
        assert len(rows)==len(inputs)*2
        for (i,d,b),r in zip([row for row in inputs for _ in range(2)],rows):
            assert int(r['case'])==i
            if d>=0:assert int(r['lower'])<=d==int(r['length'])
            if int(r['length'])>=0:replay(b,r['path'],w)
        print(w,duration,len(rows),'runs, score/hash checks OK',sum(int(r['expanded'])for r in rows),'expanded')
