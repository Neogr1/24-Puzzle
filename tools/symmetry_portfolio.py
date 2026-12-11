#!/usr/bin/env python3
"""Paired symmetry portfolio evaluation; no reference lengths used to select paths."""
import argparse,csv,math,re,statistics,time
from collections import deque
from pathlib import Path
GOAL=tuple(range(25))
INV=str.maketrans('LRUD','RLDU')
TRANS=str.maketrans('LRUD','UDLR')
def t(i): return (i%5)*5+i//5
def transpose(b): return tuple(t(b[t(i)]) for i in range(25))
def states(board,path):
    if tuple(sorted(board))!=GOAL: raise ValueError('invalid board')
    b=list(board); z=b.index(24); yield tuple(b)
    for c in path:
        p=z+{'L':-1,'R':1,'U':-5,'D':5}[c]
        if not 0<=p<25 or (c in 'LR' and p//5!=z//5): raise ValueError('illegal move')
        b[z],b[p]=b[p],b[z]; z=p; yield tuple(b)
def replay(b,p): return list(states(b,p))[-1]==GOAL
def merge(b,paths):
    paths=[p for p in paths if p is not None]
    if not paths: return None
    graph={}
    for path in paths:
        seq=list(states(b,path))
        if seq[-1]!=GOAL: raise ValueError('invalid source path')
        for a,c,m in zip(seq,seq[1:],path):
            graph.setdefault(a,{})[c]=m;graph.setdefault(c,{})[a]=m.translate(INV)
    q=deque([b]);prev={b:None}
    while q and GOAL not in prev:
        a=q.popleft()
        for c,m in graph.get(a,{}).items():
            if c not in prev: prev[c]=(a,m);q.append(c)
    out=[];a=GOAL
    while a!=b: a,m=prev[a];out.append(m)
    p=''.join(reversed(out))
    if len(p)>min(map(len,paths)) or not replay(b,p): raise ValueError('invalid merge')
    return p
def corpus(p):
    out={}
    for l in p.read_text().splitlines():
        if not l.strip() or l.startswith('#'):continue
        i,d,*b=map(int,l.split());b=tuple(b)
        if i in out or tuple(sorted(b))!=GOAL: raise ValueError('invalid corpus')
        out[i]=(d,b)
    return out
def write_transposed(src,dst):
    dst.write_text(''.join(' '.join(map(str,(i,d,*transpose(b))))+'\n' for i,(d,b) in corpus(src).items()))
def load(root,mode,ref,trans=False):
    out={}
    for f in sorted(root.glob('*.csv')):
        if not re.fullmatch(re.escape(mode)+r'_\d+\.csv',f.name):continue
        with f.open(newline='') as h:
            for r in csv.DictReader(h):
                i=int(r['case']);d,b=ref[i]
                if i in out or tuple(map(int,r['board'].split()))!=(transpose(b) if trans else b) or int(r['known_optimal'])!=d:raise ValueError('paired input mismatch')
                p=r['path'] if r['found']=='1' else None
                if p is not None:
                    if int(r['length'])!=len(p):raise ValueError('length mismatch')
                    if trans:p=p.translate(TRANS)
                    if not replay(b,p) or (d>=0 and (len(p)<d or (len(p)-d)%2)):raise ValueError('invalid solution')
                sec=float(r['seconds']);exp=int(r['expanded'])
                if not math.isfinite(sec) or sec<0 or exp<0:raise ValueError('invalid accounting')
                if r['branch_profile']!='1':raise ValueError('missing branch profile')
                enq=0;total=0
                for phase in ('pre','post'):
                    v=lambda k:int(r['branch_'+phase+'_'+k])
                    if v('legal')!=sum(v(k) for k in ('inverse','duplicate','bound','fresh','better')):raise ValueError('branch accounting')
                    enq+=v('fresh')+v('better');total+=v('expanded')
                if total!=exp:raise ValueError('expansion accounting')
                out[i]=(p,sec,exp,enq)
    if out.keys()!=ref.keys():raise ValueError('coverage '+mode)
    return out
def score(root,src,out,offset=0,count=None):
    ref=dict(list(corpus(src).items())[offset:None if count is None else offset+count])
    arms={m:load(root,m,ref,m.startswith('trans')) for m in ('orig5','trans5','orig_half','trans_half')}
    results=[]
    for i,(d,b) in ref.items():
        a,c=arms['orig_half'][i],arms['trans_half'][i];ps=[p for p in (a[0],c[0]) if p is not None]
        start=time.perf_counter();p=merge(b,ps);dt=time.perf_counter()-start
        best=min(ps,key=len) if ps else None
        for m,(path,sec,exp,enq),merge_sec in [('orig5',arms['orig5'][i],0),('trans5',arms['trans5'][i],0),('portfolio_min',(best,a[1]+c[1],a[2]+c[2],a[3]+c[3]),0),('portfolio_merge',(p,a[1]+c[1]+dt,a[2]+c[2],a[3]+c[3]),dt)]:
            if path is not None and (not replay(b,path) or (d>=0 and (len(path)<d or (len(path)-d)%2))):raise ValueError('bad output')
            results.append(dict(mode=m,case=i,known=d,length=-1 if path is None else len(path),seconds=sec,expanded=exp,enqueued=enq,merge_seconds=merge_sec,path=path or ''))
    with out.open('w',newline='') as h:
        w=csv.DictWriter(h,fieldnames=results[0]);w.writeheader();w.writerows(results)
    report(results)
def report(results):
    base={r['case']:r['length'] for r in results if r['mode']=='orig5'}
    print('| Mode | Solved | Exact | Mean extra | Worst extra | Mean length | Mean s | Exp/s | Enqueued/exp | >5.25s | W/T/L |')
    print('|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
    for mode in ('orig5','trans5','portfolio_min','portfolio_merge'):
        rows=[r for r in results if r['mode']==mode];solved=[r for r in rows if r['length']>=0];known=all(r['known']>=0 for r in rows);extra=[r['length']-r['known'] for r in solved] if known else []
        v=lambda n:sum(r[n] for r in rows);a=[(r['length'],base[r['case']]) for r in rows];wins=sum(x>=0 and (y<0 or x<y) for x,y in a);losses=sum(y>=0 and (x<0 or x>y) for x,y in a)
        fmt=lambda x:f'{x:.6f}'
        print(f"| {mode} | {len(solved)}/{len(rows)} | {sum(x==0 for x in extra) if known else '-'} | {fmt(statistics.mean(extra)) if extra else '-'} | {max(extra) if extra else '-'} | {fmt(statistics.mean(r['length'] for r in solved)) if solved else '-'} | {fmt(v('seconds')/len(rows))} | {fmt(v('expanded')/v('seconds')) if v('seconds') else '-'} | {fmt(v('enqueued')/v('expanded')) if v('expanded') else '-'} | {sum(r['seconds']>5.25 for r in rows)} | {wins}/{len(rows)-wins-losses}/{losses} |")
def summarize(root,src):
    ref=corpus(src);results=[];seen=set();modes=('orig5','trans5','portfolio_min','portfolio_merge')
    for f in sorted(root.glob('portfolio_*.csv')):
        with f.open(newline='') as h:
            for r in csv.DictReader(h):
                for k in ('case','known','length','expanded','enqueued'):r[k]=int(r[k])
                for k in ('seconds','merge_seconds'):r[k]=float(r[k])
                key=(r['mode'],r['case']);d,b=ref[r['case']]
                if key in seen or r['mode'] not in modes or d!=r['known']:raise ValueError('invalid aggregate')
                if r['length']>=0 and (len(r['path'])!=r['length'] or not replay(b,r['path']) or (d>=0 and (r['length']<d or (r['length']-d)%2))):raise ValueError('invalid aggregate path')
                if any(not math.isfinite(r[k]) or r[k]<0 for k in ('seconds','merge_seconds')):raise ValueError('bad timing')
                seen.add(key);results.append(r)
    if seen!={(m,i) for m in modes for i in ref}:raise ValueError('aggregate coverage')
    # Independently verify raw arms, but retain original shard merge timing.
    arms={m:load(root,m,ref,m.startswith('trans')) for m in ('orig5','trans5','orig_half','trans_half')}
    for r in results:
        i=r['case'];m=r['mode'];d,b=ref[i]
        a,c=arms['orig_half'][i],arms['trans_half'][i];ps=[p for p in (a[0],c[0]) if p is not None]
        p=arms[m][i][0] if m in arms else (min(ps,key=len) if ps else None) if m=='portfolio_min' else merge(b,ps)
        if r['length']!=(-1 if p is None else len(p)):raise ValueError('aggregate selection mismatch')
        expected=arms[m][i][1:] if m in arms else (a[1]+c[1]+r['merge_seconds'],a[2]+c[2],a[3]+c[3])
        if abs(expected[0]-r['seconds'])>1e-8 or expected[1:]!=(r['expanded'],r['enqueued']):raise ValueError('aggregate accounting mismatch')
    report(results)
    for mode in ('orig5','trans5','orig_half','trans_half'):
        rss=[]
        for f in root.glob(mode+'_*.time'):
            v=re.search(r'peak_rss_kib=(\d+)',f.read_text())
            if not v:raise ValueError('missing RSS')
            rss.append(int(v[1])/1024)
        if not rss:raise ValueError('missing time logs')
        print(f'{mode}: peak process RSS {max(rss):.3f} MiB')
    print('Max merge seconds:',max(r['merge_seconds'] for r in results))
def test():
    b=list(GOAL);b[23],b[24]=b[24],b[23];b=tuple(b)
    assert transpose(transpose(b))==b and replay(transpose(b),'D') and 'D'.translate(TRANS)=='R'
    assert merge(b,['RLR','R'])=='R' and merge(b,['RLR'])=='R' and merge(b,[None]) is None and merge(GOAL,['LR'])==''
    for p in ('R','RLR','UDR'):
        seq=list(states(b,p));assert list(states(transpose(b),p.translate(TRANS)))==list(map(transpose,seq))
    print('PASS symmetry and path-union tests')
def main():
    p=argparse.ArgumentParser();sub=p.add_subparsers(dest='cmd',required=True);sub.add_parser('test')
    x=sub.add_parser('transpose');x.add_argument('src',type=Path);x.add_argument('dst',type=Path)
    x=sub.add_parser('score');x.add_argument('root',type=Path);x.add_argument('src',type=Path);x.add_argument('out',type=Path);x.add_argument('--offset',type=int,default=0);x.add_argument('--count',type=int)
    x=sub.add_parser('summary');x.add_argument('root',type=Path);x.add_argument('src',type=Path)
    a=p.parse_args()
    if a.cmd=='test':test()
    elif a.cmd=='transpose':write_transposed(a.src,a.dst)
    elif a.cmd=='score':score(a.root,a.src,a.out,a.offset,a.count)
    else:summarize(a.root,a.src)
if __name__=='__main__':main()
