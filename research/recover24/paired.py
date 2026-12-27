from describe import *
def test(name):
    a=read(name)
    ids={int(r['id'])for r in a}
    outcomes=[{int(r['id'])for r in a if int(r['arm'])==j and r['path']} for j in [0,1]]
    x,y=outcomes
    gain=len(y-x);loss=len(x-y);n=loss+gain
    p=min(1,2*sum(math.comb(n,i) for i in range(min(gain,loss)+1))/2**n)
    print(name,len(ids),'both',len(x&y),'learned only',gain,'original only',loss,'neither',len(ids-x-y),'paired sign p',round(p,6))
    if name=='wide':
        hard={10043,10257,20064,20227,40225,40272,40297,40323,40424}
        print('formerly unsolved now recovered',sorted(hard&y),'still missed',sorted(hard-y))
    for arm in (0,1):
        for s in sorted({int(r['schedule'])for r in a}):
            print(arm,s,sum(bool(r['path'])for r in a if int(r['arm'])==arm and int(r['schedule'])==s))
if __name__=='__main__':
    for name in sys.argv[1:]:test(name)
