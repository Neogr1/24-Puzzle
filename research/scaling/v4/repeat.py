from dev import *
import subprocess
from bench import replay
def repeat():
    b=next(list(map(int,r['board'].split()))for r in csv.DictReader(open('test/input6.csv'))if r['case']=='362')
    seq=('362 1 '+' '.join(map(str,b))+'\n')*3
    f=subprocess.run(['taskset','-c','8','/tmp/mix','6','4.70'],input=seq,text=True,capture_output=True,check=True)
    rows=list(csv.DictReader(f.stdout.splitlines()))
    assert len(rows)==3
    for r in rows:
        replay(b,r['path'],6)
        assert len(r['path'])==int(r['length']) and float(r['seconds'])<=5
    open('repeat.csv','w').write(f.stdout)
if __name__=='__main__':repeat()
