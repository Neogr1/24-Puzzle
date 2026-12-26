"""A second, separately timed budget. It may start only with our own replayed route."""
from test import *
s=Path('v8.cpp').read_text()
s=s.replace('int& passes){\n        Answer ans;', 'int& passes,const string& seed){\n        Answer ans;')
s=s.replace('mt19937 rng(73812),jump(218);','mt19937 rng(912473),jump(882);')
s=s.replace('string champion;','''if(seed.empty()||!replay(b,seed))throw logic_error("invalid incumbent");
        string champion=seed;
        ans.path=seed;''')
s=s.replace('mt19937 pick(183023);','mt19937 pick(7129753);')
s=s.replace('for(int j=0;j<(cycle','for(int j=4;j<(cycle')
s=s.replace('int round=j/24;', 'int round=2+j/24;')
s=s.replace('auto start=Clock::now();int lower', 'string seed;if(!(cin>>seed))return 2;auto start=Clock::now();int lower')
s=s.replace('p.solve(b,arm,seconds,passes);','p.solve(b,arm,seconds,passes,seed);')
Path('continue.cpp').write_text(s)
subprocess.run(['g++','-std=c++20','-O3','-march=native','continue.cpp','-o','/tmp/continue8'],check=True)
tag=sys.argv[1] if len(sys.argv)>1 else 'first'
assert tag in ('first','second')
b,d=source(7,'p11' if tag=='first' else 'p9_10')
old={int(r['case']):r for r in csv.DictReader(open(tag+'.csv'))if int(r['model'])==11}
assert b.keys()==old.keys()
def worker(c):
    ids=list(b)[c::8]
    seq=''.join(' '.join(map(str,[i,1,*b[i],old[i]['path']]))+'\n'for i in ids)
    p=subprocess.run(['taskset','-c',str(c),'/tmp/continue8','7','4.7','11'],input=seq,text=True,capture_output=True,check=True)
    records=list(csv.DictReader(p.stdout.splitlines()))
    assert len(records)==len(ids)
    for i,r in zip(ids,records):
        assert int(r['case'])==i and len(r['path'])==int(r['length'])<=int(old[i]['length'])
        check(b[i],r['path'],7)
        r['total_seconds']=float(old[i]['seconds'])+float(r['seconds'])
        assert r['total_seconds']<=10
        r['public']=d[i];r['first']=old[i]['length']
    return records
with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(worker,range(8)),[])
with open('continue.csv' if tag=='first' else 'continue2.csv','w')as f:
    out=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');out.writeheader();out.writerows(rows)
v={int(r['case']):int(r['length'])for r in rows}
report(d,v,'extended vs public')
report({i:int(x['length'])for i,x in old.items()},v,'extended vs first')
print(max(r['total_seconds']for r in rows))
