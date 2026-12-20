"""Offline upper bounds. Never feed historical witnesses into the timed solver."""
import csv
from pathlib import Path
import sys
from score_corner import boards, check, replay, repo

steps = dict(U=-5,D=5,L=-1,R=1)
inverse = str.maketrans("UDLR","DURL")
moves = [[(z+d,m) for m,d in steps.items() if 0<=z+d<25 and
          (abs(d)==5 or z//5==(z+d)//5)] for z in range(25)]


def ball(a,z,remaining,prev=-1,path=""):
    yield bytes(a),path
    if remaining:
        for j,m in moves[z]:
            if j==prev:
                continue
            a[z],a[j]=a[j],a[z]
            yield from ball(a,j,remaining-1,z,path+m)
            a[z],a[j]=a[j],a[z]


def bridge(board,paths):
    # Prefix and suffix at each observed state can come from different paths.
    ends={}
    best=min(paths,key=len)
    for p in paths:
        a=list(board)
        z=a.index(24)
        for i in range(len(p)+1):
            state=bytes(a)
            pre,post=ends.get(state,(p,p))
            ends[state]=min(pre,p[:i],key=len),min(post,p[i:],key=len)
            if i<len(p):
                j=z+steps[p[i]]
                a[z],a[j]=a[j],a[z]
                z=j
    # Meet two half-bridges. Retain the cheapest prefix arriving at each state.
    reached={}
    for state,(pre,_) in ends.items():
        for target,mid in ball(list(state),state.index(24),5):
            old=reached.get(target)
            if old is None or len(old)>len(pre)+len(mid):
                reached[target]=pre+mid
    for state,(_,post) in ends.items():
        for target,mid in ball(list(state),state.index(24),5):
            pre=reached.get(target)
            if pre is not None and len(pre)+len(mid)+len(post)<len(best):
                best=pre+mid[::-1].translate(inverse)+post
    check(replay(board,best),"bridge replay")
    return best


def run(dest,extra=None,mined=None,confirmation=None):
    docs=repo/"docs/research"
    b=boards(repo/"benchmarks/uniform","uniform4096")
    records={int(r["id"]):r for r in csv.DictReader((docs/"segment-records.csv").open())}
    paths={i:{r["path"]:"base"} for i,r in records.items()}
    sources=[docs/(name+"-raw.csv") for name in ("long","timing","fixed","archive")]
    def include(source):
        for r in csv.DictReader(source.open()):
            i=int(r["case"])
            for p in [r["original"],r["path"],*r.get("archive","").split()]:
                paths[i].setdefault(p,source.stem)
    for source in sources:
        include(source)
    if mined:
        initial={i:min(ps,key=len) for i,ps in paths.items()}
        expected=sorted(records,key=lambda i:int(records[i]["lower"])-len(initial[i]))[:48]
        seen=set()
        for r in csv.DictReader(mined.open()):
            i=int(r["id"])
            check(i not in seen and len(r["path"])==int(r["upper"])<=int(r["start"]),i)
            check(int(r["lower"])==int(records[i]["lower"]),i)
            cut=int(r["cut"])
            check(len(initial[i])==int(r["start"]) and r["path"].startswith(initial[i][:cut]),i)
            check((cut==0 and r["path"]==initial[i]) or 8<=cut<=len(initial[i])-90,i)
            seen.add(i)
            paths[i].setdefault(r["path"],"suffix12")
        check(seen==set(expected),"wrong mining sample")
    for source in (extra,confirmation):
        if source:
            include(source)
    with dest.open("w",newline="") as stream:
        out=csv.writer(stream,lineterminator="\n")
        out.writerow(["id","lower","base","stored","upper","source","paths","path"])
        for i,ps in sorted(paths.items()):
            r=records[i]
            check(len(r["path"])==int(r["upper"]) and all(replay(b[i],p) for p in ps),i)
            prior=min(ps,key=len)
            best=bridge(b[i],ps) if len(ps)>1 else prior
            check(int(r["lower"])<=len(best)<=len(prior),i)
            out.writerow([i,r["lower"],r["upper"],len(prior),len(best),ps.get(best,"bridge"),len(ps),best])


if __name__=="__main__":
    run(*map(Path,sys.argv[1:]))
