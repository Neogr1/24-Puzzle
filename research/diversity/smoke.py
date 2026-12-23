"""Use public board 41 as a sample only. No reference label is passed to C++."""
import sys,subprocess,csv,io
from corpus import corpus
from score import replay
model=sys.argv[1]
g=list(range(25))
one=g[:];one[-1],one[-2]=one[-2],one[-1]
bad=g[:];bad[0],bad[1]=1,0
k,board=next((k,b) for i,k,*b in corpus() if i==41)
def line(arg,b):return ' '.join([arg]+[str((v+1)%25) for v in b])+'\n'
neg=subprocess.run([model],input='5 4 5\n'+line('5',bad)+line('5',25*[0])+line('0',g),text=True,capture_output=True)
assert neg.returncode==2 and len(neg.stdout.splitlines())==1
tests=[('5',g,0,19),('10',one,1,20),('30',one,1,12)]
for arg,arm in [('5-base',9),('5-alt',14),('5-blend',15),('5-cycle',16),('5-hard',17),('5-equal',18)]:
    tests.append((arg,one,1,arm))
tests += [(arg,board,k,arm) for arg,arm in [('5',19),('10',20),('30',12),('5-restart',21),('5-cross',22),('5-cross-alt',23),('5-shift',24),('5-compact',25)]]
if '--diverse' in sys.argv:
    tests=[('10-diverse',g,0,27),('10-diverse',one,1,27),('5-compact',one,1,25)]
tests+=[('10-diverse',b,k,27) for i,k,*b in corpus() if i in (143,351,420)]
if "--route" in sys.argv:
    tests=[("5-reserve",g,0,29),("5-route",one,1,30),("5-compact",one,1,25)]
    tests+=[(arg,b,k,m) for i,k,*b in corpus() if i in (48,143,351,420) for arg,m in [("5-reserve",29),("5-route",30),("5-split",31)]]
if "--robust" in sys.argv or "--early" in sys.argv:
    tests=[("5-robust",g,0,32),("5-robust",one,1,32)]
    tests+=[("5-robust",b,k,32) for i,k,*b in corpus() if i in (48,143,351,420,1012,1014,1018,1048)]
if "--early" in sys.argv:tests=[("5-early",b,k,33)for _,b,k,_ in tests]
out=subprocess.run([model],input=''.join(line(a,b) for a,b,_,_ in tests),text=True,capture_output=True)
assert out.returncode==0,out.stderr
rows=list(csv.DictReader(io.StringIO(out.stdout)))
assert len(rows)==len(tests)
for i,((a,b,k,m),r) in enumerate(zip(tests,rows),1):
    replay(b,r['path'])
    assert int(r['case'])==i and int(r['opt'])==-1 and int(r['mode'])==m
    assert int(r['lower'])<=k<=len(r['path'])==int(r['length'])
    if k<=1:assert int(r['length'])==k
    print(a,'length',r['length'],'lower',r['lower'],'seconds',r['seconds'])
print('valid',len(tests),'invalid rejected',4)
