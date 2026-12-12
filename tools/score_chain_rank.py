#!/usr/bin/env python3
"""Paired beam-specific accounting, in addition to score_quality replay."""
import csv,re,sys,statistics
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2]);base=load_rows(root,'warm2',cases)
print('| Mode | W/T/L | Both solved | Seed solved | Seed mean length | Beam improved seeds | Beam exp | Legal/exp | Nonreverse/exp | Enqueued/exp | Dropped | Passes | Layers | Rank evals | Rank truncations | Higher h retained | Diversity slots | Diversity layers | Core passes | Diverse passes | Suffix probes | Suffix exp | Suffix success | Suffix moves |')
print('|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
for mode in ('mix3','finish0','finish1'):
    other=load_rows(root,mode,cases);wins=ties=losses=both=0
    for i,x in base.items():
        y=other[i];both+=x['found'] and y['found']
        a=x['length'] if x['found'] else float('inf');b=y['length'] if y['found'] else float('inf')
        wins+=b<a;ties+=b==a;losses+=b>a
    rows=[]
    for f in root.glob('*.csv'):
        if re.fullmatch(mode+r'_\d+\.csv',f.name):
            with f.open(newline='') as h:rows.extend(csv.DictReader(h))
    fields=('expanded','seed_expanded','beam_expanded','beam_legal','beam_inverse','beam_duplicate','beam_bound','beam_enqueued','beam_dropped','beam_passes','beam_layers','beam_improvements','rank_evaluations','rank_truncations','rank_higher_kept','diversity_reserved','diversity_layers','core_passes','diverse_passes','suffix_probes','suffix_expanded','suffix_success','suffix_moves')
    totals=dict.fromkeys(fields,0);seeds=[];improved=0
    for r in rows:
        v={k:int(r[k]) for k in fields};e=v['beam_expanded'];seed=int(r['seed_length']);length=int(r['length'])
        if min(v.values())<0 or v['expanded']!=v['seed_expanded']+e+v['suffix_expanded'] or v['beam_legal']!=sum(v[k] for k in ('beam_inverse','beam_duplicate','beam_bound','beam_enqueued')) or not 2*e<=v['beam_legal']<=4*e or v['beam_inverse']>e or v['beam_dropped']>v['beam_enqueued']:raise ValueError('beam accounting')
        if seed>=0:
            seeds.append(seed)
            if not 0<=length<=seed:raise ValueError('lost incumbent')
            improved+=length<seed
        if seed!=-1 or v['seed_expanded']:raise ValueError('pure beam seed')
        if mode=='beam' and any(v[k] for k in ('rank_evaluations','rank_truncations','rank_higher_kept')):raise ValueError('control rank stats')
        if mode!='beam' and ((v['rank_evaluations']>v['beam_enqueued'] if mode in ('mix3','finish0','finish1') else v['rank_evaluations']!=v['beam_enqueued']) or v['rank_truncations']>v['beam_layers'] or v['rank_higher_kept']>v['beam_enqueued']):raise ValueError('rank stats')
        if v['suffix_success']>v['suffix_probes'] or v['suffix_expanded']>128*v['suffix_probes'] or v['suffix_moves']>26*v['suffix_success'] or v['suffix_probes']>8*v['beam_layers'] or v['suffix_success']>v['beam_improvements']:raise ValueError('suffix accounting')
        if mode=='mix3' and any(v[k] for k in ('suffix_probes','suffix_expanded','suffix_success','suffix_moves')):raise ValueError('unexpected suffix')
        if v['core_passes']+v['diverse_passes']!=v['beam_passes']:raise ValueError('pass accounting')
        if mode in ('mix3','finish0','finish1') and v['core_passes']-v['diverse_passes'] not in (0,1):raise ValueError('alternation')
        if mode=='cutoff4' and v['diverse_passes']:raise ValueError('control diverse pass')
        if mode=='diverse3' and v['core_passes']:raise ValueError('diverse control pass')
        if v['rank_higher_kept']!=v['diversity_reserved'] or v['diversity_layers']>v['rank_truncations']:raise ValueError('diversity accounting')
        if mode in ('rankv2','cutoff4') and (v['rank_higher_kept'] or v['diversity_layers']):raise ValueError('control changed cutoff')
        for k in fields:totals[k]+=v[k]
    e=max(1,totals['beam_expanded']);mean=f'{statistics.mean(seeds):.3f}' if seeds else '-'
    print(f"| {mode} | {wins}/{ties}/{losses} | {both} | {len(seeds)} | {mean} | {improved} | {totals['beam_expanded']} | {totals['beam_legal']/e:.4f} | {(totals['beam_legal']-totals['beam_inverse'])/e:.4f} | {totals['beam_enqueued']/e:.4f} | {totals['beam_dropped']} | {totals['beam_passes']} | {totals['beam_layers']} | {totals['rank_evaluations']} | {totals['rank_truncations']} | {totals['rank_higher_kept']} | {totals['diversity_reserved']} | {totals['diversity_layers']} | {totals['core_passes']} | {totals['diverse_passes']} | {totals['suffix_probes']} | {totals['suffix_expanded']} | {totals['suffix_success']} | {totals['suffix_moves']} |")
