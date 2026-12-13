import csv,sys,json
from pathlib import Path
from collections import Counter,defaultdict
from compose_ppsr_overlap import perm,positions
from compose_ppsr_long import transform
from score_sequence_pair import replay
root=Path(sys.argv[1]);plan=Path(sys.argv[2]);seeds={}
for l in plan.read_text().splitlines():
    s,m,i,d,p,*b=l.split();seeds[s,m,int(i)]=(int(d),p,tuple(map(int,b)))
train={k:v for k,v in seeds.items() if k[0]!='deepcubea496'}
test={k:v for k,v in seeds.items() if k[0]=='deepcubea496'}
assert len(train)==300 and len(test)==992
assert not {v[2] for v in train.values()} & {v[2] for v in test.values()}
rules={};seen=set();stats=Counter()
for f in sorted(root.glob('shard_*.csv')):
    for r in csv.DictReader(f.open()):
        k=r['suite'],r['seed_mode'],int(r['case'])
        assert k not in seen;seen.add(k)
        d,p,b=train[k];out=r['path'];n=int(r['length'])
        assert tuple(map(int,r['board'].split()))==b and len(out)==n and int(r['seed_length'])==len(p) and int(r['known_optimal'])==d and n in (len(p),len(p)-2)
        assert d<0 or n>=d
        replay(b,out)
        stats['cases']+=1;stats['seconds']+=float(r['seconds'])
        for field in ('windows','nodes','capped'):stats[field]+=int(r[field])
        z=int(r['z']);lo=int(r['lo']);a=r['lhs'];v=r['rhs']
        if n==len(p):
            assert z==lo==-1 and not a and not v
            continue
        assert 24<=len(a)<=60 and len(v)+2==len(a) and p[lo:lo+len(a)]==a
        assert positions(b.index(24),p[:lo])[-1]==z and perm(z,a)==perm(z,v)
        assert p[:lo]+v+p[lo+len(a):]==out
        stats['improved']+=1;stats['gain']+=2
        for t in range(8):
            rz,ra=transform(z,a,t);_,rv=transform(z,v,t)
            assert perm(rz,ra)==perm(rz,rv)
            if (rz,ra) not in rules or (len(rv),rv)<(len(rules[rz,ra]),rules[rz,ra]):rules[rz,ra]=rv
assert seen==set(train)
with (root/'mined.rules').open('w') as f:
    for (z,a),b in sorted(rules.items()):f.write(f'{z} {a} {b}\n')
lengths=sorted({len(a) for z,a in rules},reverse=True)
def rewrite(b,p):
    applied=0
    while True:
        z=b.index(24);found=False
        for i in range(len(p)):
            for n in lengths:
                a=p[i:i+n]
                if len(a)!=n:continue
                if (z,a) in rules:
                    p=p[:i]+rules[z,a]+p[i+n:];applied+=1;found=True;break
            if found:break
            z=positions(z,p[i])[-1]
        if not found:return p,applied
res={}
with (root/'transfer.csv').open('w') as f:
    w=csv.writer(f);w.writerow(['split','suite','seed_mode','case','seed_length','length','applied','path'])
    for name,data in [('train_resubstitution',train),('heldout_public',test)]:
        s=Counter()
        for k,(d,p,b) in data.items():
            out,a=rewrite(b,p);replay(b,out)
            assert len(out)<=len(p) and (d<0 or len(out)>=d)
            s['cases']+=1;s['improved']+=len(out)<len(p);s['gain']+=len(p)-len(out);s['applied']+=a
            if d>=0:s['new_exact']+=len(out)==d and len(p)!=d
            w.writerow([name,*k,len(p),len(out),a,out])
        res[name]=dict(s)
print(json.dumps({'mining':dict(stats),'expanded_rules':len(rules),'rule_lengths':dict(Counter(len(a) for z,a in rules)),'transfer':res},indent=2))
