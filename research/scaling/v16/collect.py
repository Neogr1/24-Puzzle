from bench import *
rng=random.Random(216603)
train=[]
for i in range(160):
    b=list(range(49))
    while True:
        rng.shuffle(b)
        if sum(t>u for j,t in enumerate(b)if t<48 for u in b[j+1:])%2==0:break
    train.append(b)
assert len(set(map(tuple,train)))==len(train) and not set(map(tuple,train)) & set(map(tuple,states+sum([list(source(k).values())for k in ['dev','test','confirm','final','fresh']],[])))
def worker(c):
    inputs=''.join(' '.join(map(str,[i,1,*train[i]]))+'\n'for i in range(c,len(train),8))
    p=subprocess.run(['taskset','-c',str(c),'/tmp/fixedL','7','3.3','0'],input=inputs,capture_output=True,text=True,check=True)
    for r in csv.DictReader(p.stdout.splitlines()):check(train[int(r['case'])],r['path'],7)
    return p.stderr.splitlines()[1:]
with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(worker,range(8)),[])
print(len(rows),'repairs')
open('train.dat','w').write('\n'.join(rows)+'\n')
