from pathlib import Path
import pickletools,sys,csv
from test import sample
for w in [6,7]:
    source=Path(sys.argv[2])/'results'/f'puzzle{w*w-1}'/'results.pkl'
    arr=[]
    for op,v,k in pickletools.genops(source.read_bytes()):
        if isinstance(v,bytes)and len(v)==w*w:arr.append([(x-1)%(w*w)for x in v])
        if len(arr)==500:break
    from paired import read
    b,d=read(w)
    assert arr==b
    print(w,len(arr),'public inputs match result file in order')
    if w==6:
        for r in csv.DictReader(open('repeat.csv')):
            assert int(r['case'])==362
            path=r['path'];a=arr[362][:];z=a.index(35)
            for m in path:
                q=z+{'U':-6,'D':6,'L':-1,'R':1}[m]
                assert 0<=q<36 and abs(q//6-z//6)+abs(q%6-z%6)==1
                a[q],a[z]=a[z],a[q];z=q
            assert a==list(range(36)) and len(path)==int(r['length'])<d[362]
            print(362,len(path),d[362],float(r['seconds']))
