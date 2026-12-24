from stats6 import *
rows=list(csv.DictReader(open('passes.csv')))
assert len(rows)==1440
for a in [0,13,14]:
    x=[r for r in rows if int(r['plan'])==a]
    start={int(r['case']):int(r['before']) for r in x if int(r['step'])==4}
    end={int(r['case']):int(r['after']) for r in x if int(r['step'])==23}
    assert len(start)==len(end)==24
    if not a:ref=end;first=start
    else:assert first==start
    if a==13:sol=end
    print(a, 'mean expanded',sum(int(r['expanded']) for r in x)/24, 'improvements',sum(int(r['after'])<int(r['before']) for r in x),'new equal',sum(r['changed']=='1' and r['before']==r['after']for r in x))
    report(start,end,'after fourth vs last')
    if a:report(ref,end,'vs 0')
    if a==14:report(end,sol,'13 vs 14')
control=list(csv.DictReader(open('control.csv')))
assert len(control)==480
baseline={int(r['case']):int(r['after'])for r in control if int(r['step'])==23}
assert {int(r['case']):int(r['before'])for r in control if int(r['step'])==4}==first
print('control mean expanded',sum(int(r['expanded'])for r in control)/24)
report(baseline,sol,'13 vs 113')
