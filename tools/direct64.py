import sys,csv,zipfile,statistics
from rev8_gap_profile import read,repo,replay
from bridge_audit import check
data=read(sys.argv[1])
with zipfile.ZipFile(sys.argv[1]) as z:
    rev={int(r['case']):r for f in z.namelist() if f.startswith('deepcubea496_30s/rev8_') and f.endswith('.csv') for r in csv.DictReader(z.read(f).decode().splitlines())}
boards={}
for line in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines():
    if not line or line.startswith('#'):continue
    i,d,*board=map(int,line.split())
    if data[i][0]>=5:boards[i]=board
if len(sys.argv)==2:
    for i,b in boards.items():
        x=rev[i]['path'];print(i,data[i][2],x,x,0,*b)
    sys.exit()
done=set();solutions={};times=[];cuts=windows=0
for r in csv.DictReader(open(sys.argv[2])):
    i=int(r['case']);x=rev[i]['path'];sol=r['solution']
    check(i in boards and i not in done and r['alternative']==x and int(r['k'])==64 and r['policy']=='AA',i)
    done.add(i);times.append(float(r['seconds']))
    cuts+=int(r['cuts']);windows+=int(r['windows'])
    check(bool(sol)==bool(int(r['success'])),i)
    if sol:
        p=int(r['offset'])
        check(0<=p<=len(x)-64 and sol==x[:p]+r['bridge']+x[p+64:] and data[i][2]<=len(sol)<=len(x)-2 and replay(boards[i],sol),i)
        solutions[i]=sol
check(done==set(boards),'coverage')
errors=[(len(solutions.get(i,rev[i]['path']))-d,d) for i,(_,e,d) in data.items()]
print('wins',sorted(solutions),'cases',len(times),'cuts',cuts,'windows',windows,'median',statistics.median(times),'added per board',sum(times)/496,'optimal',sum(e==0 for e,d in errors),'total extra',sum(e for e,d in errors),'relative%',100*statistics.mean(e/d for e,d in errors))
