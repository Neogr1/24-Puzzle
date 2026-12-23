from measure import dest,csv,statistics,root,run
from paired import corpus,check,summary
from weights import audit
from pilot import rows
from score import sign
from holdout import evaluate
run([])
audit([])
import paired,reserve
def replay_group(module,name,m):
    inputs={i:b for i,u,*b in module.corpus()}
    env=list(csv.DictReader(open(dest/(name+'_env.csv'))))
    assert len(env)==19 and len({r['revision']for r in env})==1
    print(name,'mean setup',statistics.mean(float(r['load5_s'])for r in env))
    d=check([dest/f'{name}_{a}.csv' for a in (25,m)],inputs,[25,m],walk_ids=False)
    module.summary(d)
    old=root/'benchmarks/relative_transfer'
    pilot=check([old/f'pilot_{a}.csv'for a in [12,23,25]],{i:b for i,u,*b in rows()},[12,23,25])
    pairs={i:{12:p[12],23:p[23],**d[i+2000]}for i,p in pilot.items()}
    for a in (25,m):
        evaluate(pairs,a)
        print('max rss MiB',max(int(p[a]['rss_kib'])for p in d.values())/1024)
    for label,g in [('pilot',pairs),('additional200',{i:p for i,p in d.items()if 5000<i<6000})]:
        diff=[int(p[25]['length'])-int(p[m]['length'])for p in g.values()]
        w,l=sum(x>0 for x in diff),sum(x<0 for x in diff)
        print(label,'W/T/L',w,diff.count(0),l,'saved',sum(diff),'sign p',sign(w,l))
        for a in (25,m):
            print(a,'mean length',statistics.mean(int(p[a]['length'])for p in g.values()),'mean gap',statistics.mean(int(p[a]['length'])-int(p[a]['lower'])for p in g.values()))
        print('losses after opening',[(i,p[m]['passes']) for i,p in g.items() if int(p[25]['length'])<int(p[m]['length'])and p[25]['relative']==p[m]['relative']])
replay_group(paired,'paired',28)
replay_group(reserve,'reserve',29)
