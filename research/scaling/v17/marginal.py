import csv,random
rows=list(csv.DictReader(open('window.csv')))
assert len({r['case'] for r in rows})==24
print('band,windows,halfNodes,regularNodes,doubleNodes,halfGain,regularGain,doubleGain,half_to_regular,regular_to_double,win,tie,loss')
for name,g in [('low',lambda x:x<-.6),('middle',lambda x:-.6<=x<=.7),('high',lambda x:x>.7),('all',lambda x:True)]:
    group=[r for r in rows if g(float(r['score']))]
    h,b,d,u,v,w=[sum(int(r[k])for r in group)for k in ['half','regular','double','h_gain','r_gain','d_gain']]
    diff=[int(r['d_gain'])-int(r['r_gain']) for r in group]
    print(name,len(group),h,b,d,u,v,w,round(1e6*(v-u)/(b-h),3),round(1e6*(w-v)/(d-b),3),sum(x>0 for x in diff),diff.count(0),sum(x<0 for x in diff),sep=',')
