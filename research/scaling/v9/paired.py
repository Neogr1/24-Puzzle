from bridge import pair
from test9 import *
rows=[]
for tag in ('p11','p9_10'):
    rows.extend(pair(tag,False))
b,d=source(7,'p9_10_11')
both=[r for tag in ('p11','p9_10')for r in csv.DictReader(open(tag+'.csv'))]
x,y=[{int(r['case']):int(r['length']) for r in both if int(r['model'])==a}for a in [0,63]]
z={int(r['case']):int(r['shorter'])for r in rows}
for i in x:assert min(x[i],y[i])==z[i]
print('totals',*[sum(t.values())for t in (d,x,y,z)])
for k in [0,63]:
    vals=[r for r in both if int(r['model'])==k]
    print(k, 'seconds max',max(float(r['seconds'])for r in vals),'expanded mean',st.mean(int(r['expanded']) for r in vals),'rss MiB',max(int(r['rss_kib'])for r in vals)/1024)
print('max accumulated search without bridge',max(sum(float(r['seconds'])for r in both if int(r['case'])==i) for i in b))
report(x,z,'independent vs v8')
report(y,z,'independent vs v9')
def md(board):
    return sum(abs(i%7-t%7)+abs(i//7-t//7) for i,t in enumerate(board)if t!=48)
# Define the split using only initial boards, without labels or paths.
order=sorted(b,key=lambda i:(md(b[i]),i))
print('MD extremes and division',*[md(b[order[i]])for i in [0,60,61,-1]])
for tag,ids in [('low',order[:61]),('high',order[61:])]:
    def part(a):return {i:a[i]for i in ids}
    report(part(d),part(y),tag+' v9 vs public')
    report(part(d),part(z),tag+' independent vs public')
    report(part(x),part(y),tag+' v9 vs v8')
