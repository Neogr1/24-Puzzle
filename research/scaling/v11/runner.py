from compare import *
from check import md
def validate(name):
    b,d=source(7,name)
    used=set(map(tuple,source(7,'dev2')[0].values()))
    for tag in ('dev','p3_5','p4_6','random531029'):used.update(map(tuple,source(7,tag)[0].values()))
    used.update(tuple(map(int,s.split()[:-1]))for s in open('../v9/strong.txt'))
    assert not used.intersection(map(tuple,b.values()))
    rows=list(csv.DictReader(open(name+'.csv')))
    assert len(rows)==2*len(b)
    for m in ('v10','v11'):
        xs=[r for r in rows if r['version']==m]
        assert {int(r['case'])for r in xs}==b.keys()
        for r in xs:
            i=int(r['case'])
            assert int(r['public'])==d[i] and int(r['length'])==len(r['path'])>=int(r['lower'])
            assert 0<float(r['seconds'])<5
            check(b[i],r['path'],7)
        lengths={int(r['case']):int(r['length'])for r in xs}
        print(m,len(xs),'total',sum(lengths.values()),'avg',st.mean(lengths.values()),'seconds max',max(float(r['seconds'])for r in xs),'max KiB',max(int(r['rss_kib'])for r in xs),'expanded mean',round(st.mean(int(r['expanded'])for r in xs)))
        if name.startswith('p'):report(d,lengths,'vs public')
        if m=='v10':orig=lengths
        else:
            report(orig,lengths,'vs v10')
            if name.startswith('p'):
                for hi in (False,True):
                    ids=[i for i in b if (md(b[i])>=200)==hi]
                    report({i:d[i]for i in ids},{i:lengths[i]for i in ids},'MD >= 200'if hi else 'MD < 200')
def run(name):
    b,d=source(7,name)
    def worker(c):
        rows=[];ids=list(b)[c::8]
        seq=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n'for i in ids)
        for m in (['v10','v11']if c%2==0 else ['v11','v10']):
            p=subprocess.run(['taskset','-c',str(c),'/tmp/'+m+'mem','7','4.7','5'],input=seq,capture_output=True,text=True,check=True)
            rr=list(csv.DictReader(p.stdout.splitlines()))
            assert len(rr)==len(ids)
            for i,r in zip(ids,rr):
                assert int(r['case'])==i
                rows.append(dict(version=m,public=d[i],**r))
        return rows
    with ThreadPoolExecutor(8)as pool:rows=sum(pool.map(worker,range(8)),[])
    with open(name+'.csv','w')as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
if __name__=='__main__':
    for tag in ('p7_8','random916203'):
        if len(sys.argv)>1:run(tag)
        validate(tag)
