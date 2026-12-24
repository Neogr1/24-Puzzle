from public import *
import csv,subprocess
from run import check
from concurrent.futures import ThreadPoolExecutor
states,d=public(7,Path(sys.argv[1]))
wins=[r for g in (9,10)for r in csv.DictReader(open(f'split{g}/out7.csv'))if r['model']=='106'and int(r['length'])<int(r['public'])]
def replay_wins(c):
    rows=[]
    for r in wins[c::8]:
        i=int(r['case'])
        case=' '.join(map(str,[i,1,*states[i]]))+'\n'
        p=subprocess.run(['taskset','-c',str(c),'/tmp/search','7','4.70','106'],input=case*2,text=True,capture_output=True,check=True)
        records=list(csv.DictReader(p.stdout.splitlines()))
        assert len(records)==2
        for j,x in enumerate(records,1):
            assert int(x['case'])==i and int(x['length'])==len(x['path']) and float(x['seconds'])<=5
            check(states[i],x['path'],7)
            rows.append(dict(public=d[i],first=r['length'],repeat=j,**x))
    return rows
with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(replay_wins,range(8)),[])
with open('repeat.csv','w')as f:
    out=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n')
    out.writeheader();out.writerows(rows)
print([(r['case'],r['public'],r['first'],r['length'])for r in rows])
