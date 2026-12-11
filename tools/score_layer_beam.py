#!/usr/bin/env python3
"""Paired beam-specific accounting, in addition to score_quality replay."""
import csv,re,sys,statistics
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2]);base=load_rows(root,'warm2',cases)
print('| Mode | W/T/L | Both solved | Seed solved | Seed mean length | Beam improved seeds | Beam exp | Legal/exp | Nonreverse/exp | Enqueued/exp | Dropped | Passes | Layers | TT hits | TT stores | TT replacements |')
print('|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
for mode in ('beam','tt','ttwide'):
    other=load_rows(root,mode,cases);wins=ties=losses=both=0
    for i,x in base.items():
        y=other[i];both+=x['found'] and y['found']
        a=x['length'] if x['found'] else float('inf');b=y['length'] if y['found'] else float('inf')
        wins+=b<a;ties+=b==a;losses+=b>a
    rows=[]
    for f in root.glob('*.csv'):
        if re.fullmatch(mode+r'_\d+\.csv',f.name):
            with f.open(newline='') as h:rows.extend(csv.DictReader(h))
    fields=('expanded','seed_expanded','beam_expanded','beam_legal','beam_inverse','beam_duplicate','beam_bound','beam_enqueued','beam_dropped','beam_passes','beam_layers','beam_improvements','beam_tt_hits','beam_tt_stores','beam_tt_replacements')
    totals=dict.fromkeys(fields,0);seeds=[];improved=0
    for r in rows:
        v={k:int(r[k]) for k in fields};e=v['beam_expanded'];seed=int(r['seed_length']);length=int(r['length'])
        if min(v.values())<0 or v['expanded']!=v['seed_expanded']+e or v['beam_legal']!=sum(v[k] for k in ('beam_inverse','beam_duplicate','beam_bound','beam_enqueued')) or not 2*e<=v['beam_legal']<=4*e or v['beam_inverse']>e or v['beam_dropped']>v['beam_enqueued']:raise ValueError('beam accounting')
        if seed>=0:
            seeds.append(seed)
            if not 0<=length<=seed:raise ValueError('lost incumbent')
            improved+=length<seed
        if seed!=-1 or v['seed_expanded']:raise ValueError('pure beam seed')
        if v['beam_tt_hits']>v['beam_duplicate'] or v['beam_tt_replacements']>v['beam_tt_stores']:raise ValueError('TT accounting')
        if mode=='beam' and (v['beam_tt_hits'] or v['beam_tt_stores'] or int(r['beam_tt_bytes'])):raise ValueError('unexpected TT')
        if mode!='beam' and (v['beam_tt_stores']!=e or int(r['beam_tt_bytes'])!=24*2**20):raise ValueError('TT stores or memory')
        for k in fields:totals[k]+=v[k]
    e=max(1,totals['beam_expanded']);mean=f'{statistics.mean(seeds):.3f}' if seeds else '-'
    print(f"| {mode} | {wins}/{ties}/{losses} | {both} | {len(seeds)} | {mean} | {improved} | {totals['beam_expanded']} | {totals['beam_legal']/e:.4f} | {(totals['beam_legal']-totals['beam_inverse'])/e:.4f} | {totals['beam_enqueued']/e:.4f} | {totals['beam_dropped']} | {totals['beam_passes']} | {totals['beam_layers']} | {totals['beam_tt_hits']} | {totals['beam_tt_stores']} | {totals['beam_tt_replacements']} |")
