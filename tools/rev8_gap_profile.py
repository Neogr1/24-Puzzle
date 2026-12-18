"""Re-evaluate historical Rev8 paths without feeding reference lengths to search."""
import csv,sys,zipfile,hashlib
from pathlib import Path
from score_long_hard import replay,repo
def read(path):
    if hashlib.sha256(Path(path).read_bytes()).hexdigest()!='be927fde69ce4558f47662cf9ae20b1e16c7e77448e83b42991f9754ebf20144':
        raise ValueError('unexpected archive')
    boards={}
    for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
        if line and not line.startswith('#'):
            i,d,*b=map(int,line.split());boards[i]=(d,b)
    data={}
    with zipfile.ZipFile(path) as z:
        for f in z.namelist():
            if not f.startswith('deepcubea496_30s/rev8_') or not f.endswith('.csv'):continue
            for r in csv.DictReader(z.read(f).decode().splitlines()):
                i=int(r['case']);d,b=boards[i];u=int(r['length']);l=int(r['lower'])
                if i in data or not (l<=d<=u and d==int(r['known_optimal']) and len(r['path'])==u and replay(b,r['path'])):raise ValueError(i)
                data[i]=(u-l,u-d,d)
    if len(data)!=496:raise ValueError(len(data))
    return data
if __name__=='__main__':
    data=read(sys.argv[1])
    print('| 30초 상하한 차이 | 보드 | 최적 길이 미도달 | 총 초과 수 | 평균 상대 오차 |')
    print('|---|---:|---:|---:|---:|')
    for a,b in [(0,0),(1,6),(7,8),(9,10),(11,12),(13,100),(0,100)]:
        group=[(e,d) for gap,e,d in data.values() if a<=gap<=b]
        if not group:continue
        name='전체' if a==0 and b==100 else ('13 이상' if a==13 else ('0' if not b else f'{a}~{b}'))
        print('|',name,'|',len(group),'|',sum(e>0 for e,d in group),'|',sum(e for e,d in group),'|',f'{100*sum(e/d for e,d in group)/len(group):.3f}% |')
