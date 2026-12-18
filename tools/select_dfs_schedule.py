"""Choose fixed first-improvement schedules from capped training traces only."""
from score_dfs_tune import *
def pick(data,rev,base):
    cap=limit(data,IDS)
    def cost(i,m):
        r=data[i,m];return r['nodes'] if success(r,cap) else cap+1
    def evaluate(seq):
        spent=[]
        for i in IDS:
            total=0
            for m,n in seq:
                c=rev[i] if m==-1 else base[i] if m==-2 else cost(i,m)
                total+=min(c,n)
                if c<=n:break
            spent.append(min(total,cap))
        return (sum(x>=cap for x in spent),sum(spent),seq,spent)
    # A hit at exactly cap is conservatively counted as a miss here.
    single=min(evaluate([(m,cap)]) for m in range(8))
    lead=[(-1,20000000)]
    joint=min(evaluate(lead+[(m,n),(k,cap-20000000-n)]) for m in range(8) for k in range(8) if k!=m for n in range(20000000,cap-20000000,20000000))
    guarded=min(evaluate(lead+[(-2,j),(m,n),(k,cap-20000000-n-j)]) for j in range(20000000,101000000,20000000) for m in range(8) for k in range(8) if m!=k for n in range(20000000,cap-20000000-j,20000000))
    return single,joint,guarded
if __name__=='__main__':
    a=load(sys.argv[1])
    with open(sys.argv[2]) as f:rev={int(r['case']):int(r['nodes']) if r['status']=='found' else 600000001 for r in csv.DictReader(f) if r['mode']=='1'}
    with open(sys.argv[2]) as f:base={int(r['case']):int(r['nodes']) if r['status']=='found' else 600000001 for r in csv.DictReader(f) if r['mode']=='0'}
    for policy in pick(a,rev,base):print(policy)
