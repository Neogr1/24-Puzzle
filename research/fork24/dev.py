from analyze import *
def studies(d):
    records=fixed('rescue',d,{351},41)
    print('351 successful variants',[j for j in range(41) if records[351,j]['path']])
    old=timed('before',d,[351])[351]
    print('earlier candidate on 351',len(old['path']),old['updates'])
    ids=[i for i in d if i<50000]
    scores={}
    for t in ['keep','lean','front']:
        m=timed(t,d,ids)
        failures=sum(float(r['seconds'])>5 or int(r['rss_kib'])>2097152 for r in m.values())
        counts=[]
        for c in ['public','residual']:
            lens=[(len(m[i]['path']),d[i][1]) for i in ids if d[i][2]==c]
            hits=sum(s<=n for s,n in lens)
            cost=sum(s for s,n in lens)
            print(t,c,hits,cost,'late or memory breach (all)',failures)
            counts.append((hits,cost))
        scores[t]=(failures,-counts[0][0],counts[1][1])
    winner=min(scores,key=scores.get)
    print('selected',winner)
    if 'pick' in sys.argv:Path('candidate.cfg').write_text(Path({'keep':'fork1','lean':'fork2','front':'fork3'}[winner]+'.cfg').read_text())
    if 'saved' in sys.argv:
        assert (R/'candidate.cfg').read_bytes()==(R/({'keep':'fork1','lean':'fork2','front':'fork3'}[winner]+'.cfg')).read_bytes()
if __name__=='__main__':
    if not __debug__:raise RuntimeError('assertions required')
    studies(data()[0])
