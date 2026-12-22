"""Read job receipts. Store only the CPU, worker count, compiler and setup timings."""
from pathlib import Path
import re,csv,sys,statistics,collections
def fields(folder):
    for j in range(len(list(folder.glob('env_*.txt')))):
        env=(folder/f'env_{j}.txt').read_text()
        def field(pattern):
            return re.search(pattern,env,flags=re.M)[1].strip()
        def seconds(prefix):
            p=folder/f'{prefix}_{j}.txt'
            if not p.exists():return ''
            return float(re.search(r'load=([.0-9]+)s',p.read_text())[1])
        yield [j,env.splitlines()[0],field(r'^Model name:\s+(.+)$'),field(r'^g\+\+ (.+)$'),int(field(r'^workers (\d+)')),seconds('load'),seconds('quick')]
if __name__=='__main__':
    folder=Path(sys.argv[1])
    data=list(fields(folder))
    assert len({x[1] for x in data})==1
    with open(sys.argv[2],'w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['shard','revision','CPU','compiler','workers','load30_s','load5_s'])
        w.writerows(data)
    for j in (2,3,4):print(collections.Counter(x[j] for x in data))
    for j in (5,6):
        v=[x[j] for x in data if x[j]!='']
        if v:print('load',j,len(v),min(v),statistics.mean(v),max(v))
