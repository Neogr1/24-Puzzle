from run import generate,replay
import csv,sys,statistics,subprocess
from pathlib import Path
boards=generate(4,1000,2026122600)
if sys.argv[1]=='run':
    Path('fifteen/input.txt').write_text(''.join(' '.join(map(str,[i,*b]))+'\n'for i,d,b in boards))
    with open('fifteen/input.txt')as f,open('fifteen/exact.csv','w')as out:
        subprocess.run(['taskset','-c','8','/tmp/exact','/tmp/pdb15','4.7'],stdin=f,stdout=out,check=True)
rows=list(csv.DictReader(open('fifteen/exact.csv')))
assert len(rows)==len(boards)
for (i,d,b),r in zip(boards,rows):
    assert i==int(r['case'])
    if int(r['optimal'])>=0:
        assert len(r['path'])==int(r['optimal'])==int(r['last_bound'])
        replay(b,r['path'],4)
ok=[r for r in rows if int(r['optimal'])>=0 and float(r['seconds'])<=5]
print(len(ok),statistics.mean(int(r['optimal']) for r in ok),statistics.mean(float(r['seconds'])for r in rows),max(float(r['seconds'])for r in rows))
