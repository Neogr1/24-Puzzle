from collections import deque
import csv, platform, sys, time
N=9; W=3; B=8; G=((0,1,3,4),(2,5,6,7)); goal=tuple(range(N))
adj=tuple(tuple(j for j in range(N) if abs(i//W-j//W)+abs(i%W-j%W)==1) for i in range(N))
def md(a,b): return abs(a//W-b//W)+abs(a%W-b%W)
def component(g):
 seen={B}; q=[B]
 for i in q:
  for j in adj[i]:
   if j not in g and j not in seen: seen.add(j);q.append(j)
 return seen
def pdb(g):
 q=deque([(B,*g)]); d={q[0]:0}
 while q:
  s=q.popleft(); z,*p=s
  for j in adj[z]:
   t=p.copy(); w=int(j in p)
   if w: t[p.index(j)]=z
   u=(j,*t); v=d[s]+w
   if v<d.get(u,999): d[u]=v;(q.append if w else q.appendleft)(u)
 base={}
 for s,v in d.items(): base[s[1:]]=min(v,base.get(s[1:],999))
 return d,base
P=[pdb(g) for g in G]; C=[component(g) for g in G]
def evaluate(s):
 z=s.index(B); pos=[s.index(i) for i in range(N)]
 h=sum(p[0][(z,*(pos[i] for i in g))] for g,p in zip(G,P))
 fallback=sum(md(i,s[i]) for i in range(N) if s[i]!=B)
 base=zero=unsafe=fallback
 patterns=[]
 for g,p in zip(G,P):
  m=sum(md(i,pos[i]) for i in g); patterns.append((sum(1<<i for i in g),p[0][(z,*(pos[i] for i in g))]-m))
 for g,p,c in zip(G,P,C):
  if z in g: continue
  key=tuple(s[i] for i in g); m=sum(md(i,s[i]) for i in g)
  unsafe+=p[1][key]-m
  if z in c:
   base+=p[1][key]-m; zero+=p[0][(B,*key)]-m
   patterns.append((sum(1<<s[i] for i in g),p[0][(B,*key)]-m))
 cover={0:0}
 for mask,r in patterns:
  for used,v in list(cover.items()):
   if not used&mask: cover[used|mask]=max(cover.get(used|mask,0),v+r)
 mixed=fallback+max(cover.values())
 return h,max(h,base),max(h,zero),mixed,max(h,unsafe)
def run(out):
 start=time.perf_counter(); q=deque([goal]); d={goal:0}; vals={}; stats=[[0,0,0,0,0] for _ in range(5)]
 while q:
  s=q.popleft(); z=s.index(B); depth=d[s]; v=evaluate(s);vals[s]=v
  for i,x in enumerate(v):
   a=stats[i];gain=x-v[0];a[0]+=x>depth;a[1]+=gain>0;a[2]+=gain;a[3]=max(a[3],gain)
  for j in adj[z]:
   t=list(s);t[z],t[j]=t[j],t[z];t=tuple(t)
   if t not in d:d[t]=depth+1;q.append(t)
 edges=0
 for s,v in vals.items():
  z=s.index(B)
  for j in adj[z]:
   t=list(s);t[z],t[j]=t[j],t[z];u=vals[tuple(t)];edges+=1
   for i,x in enumerate(v):stats[i][4]+=x>u[i]+1
 assert len(d)==181440 and all(a[0]==0 for a in stats[:4])
 with open(out,'w',newline='') as f:
  w=csv.writer(f);w.writerow(['variant','states','directed_edges','violations','improved','mean_gain','max_gain','inconsistent_edges'])
  for name,a in zip(['regular_zero','dual_gated_base','dual_gated_zero','dual_mixed_cover','dual_ungated_base'],stats):w.writerow([name,len(d),edges,a[0],a[1],a[2]/len(d),a[3],a[4]])
 print('components',C,'seconds',time.perf_counter()-start,'python',sys.version,'platform',platform.platform())
if __name__=='__main__':run(sys.argv[1])
