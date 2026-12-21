"""Matched paired validation of the cached and original fixed-width kernels."""
import csv,sys,pathlib,statistics as st,collections
root=pathlib.Path(sys.argv[1])
data=list(csv.DictReader(open(root/'cache.csv')))
assert len(data)==64
methods=collections.defaultdict(set)
ptr={}
for f in ['wide','back']:
    for row in csv.reader(open(root.parent/'relative_beam'/(f+'.csv'))):
        k,w,first,period,upper,n,t,path=row
        ptr[k,w,first,period]=(n,path)
checked=0
for r in data:
    key=tuple(r[x] for x in ['case','width','first','period'])
    if key in ptr:
        assert ptr[key]==(r['expanded'],r['path']),r
        checked+=1
    methods[r['case']].add((r['first'],r['period']))
assert len(methods)==16 and all(len(m)==4 for m in methods.values())
def report(rows):
    a=[float(x['plain_s']) for x in rows]
    b=[float(x['cached_s']) for x in rows]
    print('rows',len(a),'time',round(sum(a),3),round(sum(b),3),'speedup',round(sum(a)/sum(b),3),'median_ratio',round(st.median(x/y for x,y in zip(a,b)),3),'faster',sum(x>y for x,y in zip(a,b)))
print('matched earlier archive',checked)
report(data)
for k in ['0','8','12','-4']:report([r for r in data if r['first']==k])
