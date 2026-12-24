from pathlib import Path
import csv,statistics as st
out=open('families.csv','w')
print('model,depth,width,families,biggest',file=out)
for k in ('base','2','4','9'):
    rows=[]
    for v in csv.reader(open('/tmp/lin'+k)):
        if v[0]!='lineage':continue
        print(*v[1:],sep=',',file=out)
        if 48<=int(v[2])<=144 and int(v[3])==160:rows.append([int(z)for z in v[4:]])
    print(k,len(rows),list(map(st.mean,zip(*rows))))
