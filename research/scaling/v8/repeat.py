from test import *
b,d=source(7,'p9_10_11')
ids=random.Random(887123).sample(sorted(b),16)
old={int(r['case']):r for f in ['first','second'] for r in csv.DictReader(open(f+'.csv')) if int(r['model'])==11}
seq=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n'for i in ids)
p=subprocess.run(['taskset','-c','8','/tmp/v8','7','4.70','11'],input=seq,text=True,capture_output=True,check=True)
rs=list(csv.DictReader(p.stdout.splitlines()))
assert len(rs)==len(ids)
for i,r in zip(ids,rs):
    assert int(r['case'])==i and int(r['length'])==len(r['path']) and float(r['seconds'])<5
    check(b[i],r['path'],7)
    r['first']=old[i]['length']
    r['public']=d[i]
with open('repeat.csv','w') as f:
    writer=csv.DictWriter(f,fieldnames=list(rs[0]),lineterminator='\n')
    writer.writeheader();writer.writerows(rs)
print([(r['case'],r['first'],r['length'])for r in rs])
