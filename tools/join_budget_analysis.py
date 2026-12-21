"""Check paired total gain vs sacrificed prefix quality and unused reverse time."""
import sys,statistics as st
from pathlib import Path
from score_join2 import variants,audit,wtl,ci
def compare(src,kind):
    rows,bs=audit(src,kind); policies=variants(kind)
    for g in (0,1):
        ids=[i for group,i in bs if group==g]
        if not ids:continue
        print(kind,g,len(ids))
        for m in policies:
            rr=[rows[g,i,m] for i in ids];base=[rows[g,i,'base'] for i in ids]
            print(m,'first -> checkpoint -> final',*[round(st.mean(len(a[x]) for a in rr),4) for x in ['first','mid','path']], 'hit boards',sum(float(a['hit'])>0 for a in rr))
            if kind=='budget':
                reserves=[]
                for a in rr:
                    left=4.7-float(a['spent']);unit=float(a['unit'])
                    reserves.append({'base':0,'save12':1.2,'pace':min(1.7,.45*left,1.25*unit),'even':.50*left}[m])
                print('reserve',*[round(v,4) for v in [min(reserves),st.median(reserves),max(reserves)]])
            if m=='base':continue
            diff=[a['n']-b['n'] for a,b in zip(base,rr)]
            print('vs base',wtl(diff),'checkpoint',wtl([len(a['mid'])-len(b['mid']) for a,b in zip(base,rr)]))
            print('notable',[(i,l['n'],r['n']) for i,l,r in zip(ids,base,rr) if abs(l['n']-r['n'])>=4][:6])
            if kind=='budget':
                vs=[rows[g,i,'save12']['n']-rows[g,i,m]['n'] for i in ids]
                print('vs save12',wtl(vs),ci(vs,8))
if __name__=='__main__':
    for kind in sys.argv[2:]:compare(Path(sys.argv[1])/kind if kind in ('local','budget') else Path(sys.argv[1]),kind)
