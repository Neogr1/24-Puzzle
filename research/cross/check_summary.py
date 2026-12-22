"""Audit timing and output coverage after running the replay scripts."""
from inputs import ROOT
import csv,statistics
d=ROOT/'benchmarks/relative_cross'
def read(names):
    return [r for name in names for r in csv.DictReader(open(d/(name+'.csv')))]
total=late=0
for names,n,env in [(['run_19','run_21','run_22','run_23'],3840,'env'),
                    (['repeat_19','repeat_22','repeat_23'],3876,'rep_env'),
                    (['confirm_1','confirm_2','confirm_3','confirm_4'],3800,'final_env'),
                    (['compact_1','compact_2','compact_3','compact_4'],2162,'compact_env')]:
    rs=read(names)
    assert len(rs)==n
    total+=n
    rows=read([env])
    assert len(rows)==(20 if env=='env' else 19)
    for name in names:
        group=read([name])
        assert all(x['path'] and float(x['seconds'])>0 for x in group)
    times=[float(r['seconds'])for r in rs]
    late+=sum(t>5 for t in times)
    print(n,'load avg',statistics.mean(float(r['load5_s'])for r in rows),
          'max time',max(times),'over 5s',sum(t>5 for t in times),
          'max rss MiB',max(int(x['rss_kib'])for x in rs)/1024)
print('total',total,'late',late)
for r in range(1,4):
    for m in (23,24):
        boards=[v for v in read([f'confirm_{r}']) if int(v['case'])%10000<=496 and int(v['mode'])==m]
        assert len(boards)==496
        hard=[x for x in boards if int(x['opt'])>=98]
        assert len(hard)==81
        print('trial',r,m,'hard',sum(x['length']==x['opt'] for x in hard),len(hard),
              'worst cases',[(int(x['case'])%10000,int(x['length'])-int(x['opt']))for x in boards if x['opt']!=x['length']])
