"""Time dilation model for the earlier matched Rev8 / DFS traces. Not new measurements."""
import csv,sys
from statistics import mean

def estimate(path):
    with open(path) as f:
        rows={(int(r['case']),r['mode']):r for r in csv.DictReader(f)}
    ids=sorted(i for (i,m) in rows if m=='gate6')
    def first(r):
        return next((float(t) for t,l in (e.split(':') for e in r['events'].split(';') if e) if int(l)==int(r['reference'])),float('inf'))
    def time(i,p):
        a,b=rows[i,'rev8long'],rows[i,'gate6'];s=float(b['split_at'])
        if s<0 or first(a)<=s:return first(a)
        def stretch(r,share):return s+(first(r)-s)/share if share else float('inf')
        return min(stretch(a,p),stretch(b,1-p))
    outputs=[]
    for n in range(101):
        t=[time(i,n/100) for i in ids]
        outputs.append((n,sum(v<=300 for v in t),round(mean(min(v,300) for v in t),3),[i for i,v in zip(ids,t) if v<=300]))
    print('best count',max(x[1] for x in outputs),'lowest capped mean',min(outputs,key=lambda x:x[2]))
    for x in outputs:
        if x[0] in (0,20,50,70,100) or (x[0] and outputs[x[0]-1][3]!=x[3]):print(x)
if __name__=='__main__':estimate(sys.argv[1])
