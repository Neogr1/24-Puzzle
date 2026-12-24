import sys;sys.path.insert(0,"../v2")
from run import *
from bench import shallow
for w in (4,6,7):
    rows=shallow(w)
    data=list(csv.DictReader(subprocess.run(['/tmp/check3',str(w),'0.025'],input=''.join(' '.join(map(str,[i,1,*b]))+'\n' for i,d,b in rows),text=True,capture_output=True,check=True).stdout.splitlines()))
    assert len(data)==len(rows)
    for r in data:
        i=int(r['case']);_,d,b=rows[i]
        assert int(r['lower'])<=d==int(r['length']),r
        replay(b,r['path'],w)
    print(w,len(data))
