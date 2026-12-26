from bench10 import *
b,d=source(7,'p4_6')
def md(a):return sum(abs(i%7-t%7)+abs(i//7-t//7) for i,t in enumerate(a)if t!=48)
rows=list(csv.DictReader(open('stages.csv')))
assert len(rows)==len(b)
for hi in [False,True]:
 r=[x for x in rows if (md(b[int(x["case"])])>=200)==hi]
 for x in r:check(b[int(x['case'])],x['path'],7)
 print(hi,len(r))
 for k in ['first','four','block','ninety','pre','length']:
    q=[int(x[k])-int(x['public']) for x in r if int(x[k])]
    print(k,len(q),round(st.mean(q),3))
