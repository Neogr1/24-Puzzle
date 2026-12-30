"""Select one frozen configuration from the development run, never from the fresh cohort."""
from data24 import R,sys,Path,develop
from measure import timed,stats
def choose():
    d,_,_=develop()
    best=None
    for tag,cfg in [('tuned','balanced'),('slim','lean')]:
        rows=timed(tag,d,d)
        if not all(float(x['seconds'])<=5 and int(x['rss_kib'])<=2097152 for x in rows.values()):continue
        public=sum(len(rows[k]['path'])==d[k][1] for k in d if d[k][2] in ('korf50','deepcubea496'))
        total=sum(len(x['path'])for x in rows.values())
        t=public,-total,cfg=='balanced',cfg
        if best is None or t>best:best=t
    assert best is not None
    cfg=best[-1]
    print('development selection',cfg,'public',best[0],'total',-best[1])
    if 'saved' in sys.argv:assert (R/'candidate.cfg').read_bytes()==(R/(cfg+'.cfg')).read_bytes()
    else:Path('candidate.cfg').write_bytes(Path(cfg+'.cfg').read_bytes())
if __name__=='__main__':choose()
