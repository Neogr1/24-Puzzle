"""Fixed, observable replay policy on all 496 archived pairs. No label in gates."""
import csv,sys,zipfile,statistics
from rev8_gap_profile import read,repo,replay
from bridge_audit import check
data=read(sys.argv[1])
with zipfile.ZipFile(sys.argv[1]) as z:
    def rows(tag):
        return {int(r['case']):r for f in z.namelist() if f.startswith('deepcubea496_30s/'+tag+'_') and f.endswith('.csv') for r in csv.DictReader(z.read(f).decode().splitlines())}
    a=rows('rev8');b=rows('warm2')
boards={}
for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
    if not line or line.startswith('#'):continue
    i,d,*board=map(int,line.split());boards[i]=board
    check(replay(board,b[i]['path']) and int(b[i]['lower'])<=d<=len(b[i]['path']),i)
def restart(i):return len(a[i]['path'])-int(a[i]['lower'])>=5
def polish(i):
    return restart(i) and len(b[i]['path'])<=len(a[i]['path']) and len(b[i]['path'])-max(int(a[i]['lower']),int(b[i]['lower']))>=5
ids={i for i in boards if polish(i)}
if len(sys.argv)==2:
    for i in sorted(ids):
        y=b[i]['path']
        print(i,data[i][2],y,y,0,*boards[i])
    sys.exit()
runs=[]
for f in sys.argv[2:]:
    results={}
    for r in csv.DictReader(open(f)):
        i=int(r['case']);y=b[i]['path'];p=int(r['offset'])
        check(i in ids and i not in results and r['alternative']==y and r['policy']=='AA' and int(r['k'])==58,i)
        check(int(r['windows'])==len(y)-57 and 0<=int(r['cuts'])<=len(y)-57,i)
        s=r['solution']
        if s:
            check(0<=p<=len(y)-58 and s==y[:p]+r['bridge']+y[p+58:] and data[i][2]<=len(s)<=len(y)-2 and replay(boards[i],s),i)
        check(bool(s)==bool(int(r['success'])),i)
        results[i]=(s,float(r['seconds']))
    check(set(results)==ids,'incomplete');runs.append(results)
    print(f,'extra wins',sorted(i for i,(s,t) in results.items() if s),'median seconds',statistics.median(t for s,t in results.values()))
for j in range(-1,len(runs)+1):
    errors=[];times=[];improved=[]
    for i,(gap,e,d) in data.items():
        s=a[i]['path'];t=float(a[i]['seconds'])
        if j>=0 and restart(i):
            s=min((s,b[i]['path']),key=len);t+=float(b[i]['seconds'])
        if polish(i) and j>0:
            for r in runs[:j]:
                alt,dt=r[i];t+=dt
                if alt:s=alt;break
        if len(s)<len(a[i]['path']):improved.append(i)
        errors.append((len(s)-d,(len(s)-d)/d));times.append(t)
    print(j,sum(e==0 for e,_ in errors),sum(e for e,_ in errors),100*statistics.mean(p for _,p in errors),statistics.mean(times),sorted(improved))
