"""Recompute all results without puzzle DB files. Never combine two timings for one model."""
from pilot import check,rows,report,kind,out
from compare import corpus,summary
from holdout import evaluate
from probe_report import audit
from score import sign
import csv,statistics
def group(prefix,arms,boards,walk):
    env=list(csv.DictReader(open(out/f'{prefix}_env.csv')))
    assert len(env)==19 and len({r['revision']for r in env})==1
    print(prefix,'revision',env[0]['revision'],'mean setup',statistics.mean(float(r['load5_s'])for r in env))
    d=check([out/f'{prefix}_{m}.csv' for m in arms],boards,arms,walk_ids=walk)
    for m in arms:
        t=[float(p[m]['seconds'])for p in d.values()]
        print('model',m,'count',len(t),'max time',max(t),'late',sum(s>(30 if m==12 else 10 if m==27 else 5)for s in t),
              'peak worker MiB',max(int(p[m]['rss_kib']) for p in d.values())/1024)
    return d
if __name__=='__main__':
    if not __debug__:raise RuntimeError('Do not disable assertions')
    for arm in ('dual','diverse','wide','residual','scale'):audit(arm,[])
    first={i:b for i,k,*b in rows()}
    second={i:b for i,k,*b in corpus()}
    pilot=group('pilot',[12,23,25],first,True)
    report(pilot)
    for m in (23,25):evaluate(pilot,m)
    duel=group('compare',[25,26],second,False)
    summary(duel)
    paired={}
    for i,b in first.items():
        assert second[i+2000]==b
        # Keep only the control from the paired second run for the 25 vs 26 decision.
        paired[i]={12:pilot[i][12],23:pilot[i][23],**duel[i+2000]}
    for m in (25,26):evaluate(paired,m)
    for k in ('uniform','walk80','walk300','all'):
        diff=[int(p[25]['length'])-int(p[26]['length'])for i,p in paired.items() if kind(i)==k or k=='all']
        w,l=sum(x>0 for x in diff),sum(x<0 for x in diff)
        print(k,'26 vs 25 W/T/L',w,diff.count(0),l,'saved',sum(diff),'sign p',sign(w,l))
    from progressive import summary as stage_summary
    staged=group('staged',[25,27],second,False)
    stage_summary(staged)
    combined={i:{12:pilot[i][12],23:pilot[i][23],**staged[i+2000]}for i in first}
    for m in (25,27):evaluate(combined,m,10 if m==27 else 5)
    for m in (25,27):
        ref=[p[m]for i,p in staged.items()if i<=496]
        print('public',m,'average seconds',statistics.mean(float(r['seconds']) for r in ref),'proofs',sum(r['lower']==r['length']for r in ref))
