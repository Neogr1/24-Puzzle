"""Compare the web schedule as an extra reference in a separate, non-counterbalanced run."""
from data24 import sample,develop
from measure import timed,stats,compare
def check():
    d,g=sample()
    dev,_,_=develop()
    w,a,b=[timed(tag+'A',d,g['A'])|timed(tag+'B',d,g['B']) for tag in ['web','control','model']]
    stats('web schedule',w)
    fresh=sorted(set(d)-set(dev))
    for name,ids in [('dev64',sorted(dev)),('new128',fresh)]+[(t,[k for k in fresh if d[k][2]==t]) for t in ['uniform','walk80','walk300','md96']]:
        compare('vs early '+name,ids,w,b)
        if name=='dev64':
            print('dev target hits',*[sum(len(r[k]['path'])<=dev[k][1]for k in ids)for r in (w,a,b)])
        else:
            best={k:min(len(r[k]['path'])for r in (w,a,b))for k in ids}
            for tag,run in [('early',w),('control',a),('model',b)]:
                excess=[len(run[k]['path'])-best[k]for k in ids]
                print('three runs',name,tag,'ties best',excess.count(0),'total extra',sum(excess),'max',max(excess))
if __name__=='__main__':check()
