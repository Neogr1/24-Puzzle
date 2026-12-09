#!/usr/bin/env python3
"""Audit packed solver's incumbent trace and report first/best solution latency."""
import argparse,csv,math,statistics
from pathlib import Path
def summarize(root,mode,count):
    rows={}
    for p in sorted(root.glob(mode+'_*.csv')):
        with p.open(newline='') as f:
            for r in csv.DictReader(f):
                k=int(r['case'])
                if k in rows:raise ValueError('duplicate case')
                rows[k]=r
    if len(rows)!=count:raise ValueError('coverage')
    first=[];best=[];lengths=[];gain=[];updates=[];pre=[]
    for r in rows.values():
        if r['found']!='1':raise ValueError('unsolved input')
        fl=int(r['first_solution_length']);l=int(r['length']);ft=float(r['first_solution_seconds']);bt=float(r['best_solution_seconds']);total=float(r['seconds']);u=int(r['solution_updates'])
        if not (0<=l<=fl and (fl-l)%2==0 and 1<=u<=1+(fl-l)//2 and (u!=1 or fl==l) and all(math.isfinite(t) for t in (ft,bt,total)) and 0<=ft<=bt<=total+1e-6):raise ValueError('invalid incumbent trace')
        first.append(ft);best.append(bt);lengths.append(fl);gain.append(fl-l);updates.append(u);pre.append(int(r['branch_pre_expanded']))
    p95=lambda x:sorted(x)[math.ceil(.95*len(x))-1]
    return dict(mode=mode,n=count,first_length_mean=statistics.mean(lengths),first_seconds_mean=statistics.mean(first),first_seconds_p95=p95(first),best_seconds_mean=statistics.mean(best),best_seconds_p95=p95(best),mean_improvement=statistics.mean(gain),mean_updates=statistics.mean(updates),mean_pre_expanded=statistics.mean(pre))
def main():
    p=argparse.ArgumentParser();p.add_argument('root',type=Path);p.add_argument('--count',type=int,required=True);p.add_argument('--modes',nargs='+',required=True);a=p.parse_args();out=[summarize(a.root,m,a.count) for m in a.modes];w=csv.DictWriter(__import__('sys').stdout,fieldnames=out[0].keys());w.writeheader();w.writerows(out)
if __name__=='__main__':main()
