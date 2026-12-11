#!/usr/bin/env python3
"""Paired beam-specific accounting, in addition to score_quality replay."""
import csv,re,sys,statistics
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2]);base=load_rows(root,'warm2',cases)
print('| Mode | W/T/L | Both solved | Seed solved | Seed mean length | Beam improved seeds | Beam exp | Legal/exp | Nonreverse/exp | Enqueued/exp | Dropped | Passes | Layers | Rank evals | Rank truncations | Higher h retained | Gated passes | ID checks | Speculative prunes | Prefix layers | Switches | Weight updates | Cut updates | Target updates | Restarts | Root layers | Subroot layers | Prefix improvements | Tight cap prunes |')
print('|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
for mode in ('ranktie','prefixfixed','prefixadaptive'):
    other=load_rows(root,mode,cases);wins=ties=losses=both=0
    for i,x in base.items():
        y=other[i];both+=x['found'] and y['found']
        a=x['length'] if x['found'] else float('inf');b=y['length'] if y['found'] else float('inf')
        wins+=b<a;ties+=b==a;losses+=b>a
    rows=[]
    for f in root.glob('*.csv'):
        if re.fullmatch(mode+r'_\d+\.csv',f.name):
            with f.open(newline='') as h:rows.extend(csv.DictReader(h))
    fields=('expanded','seed_expanded','beam_expanded','beam_legal','beam_inverse','beam_duplicate','beam_bound','beam_enqueued','beam_dropped','beam_passes','beam_layers','beam_improvements','rank_evaluations','rank_truncations','rank_higher_kept','id_gate_passes','id_gate_checks','id_gate_pruned','prefix_layers_total','prefix_switches','prefix_weight_updates','prefix_cut_updates','prefix_target_updates','prefix_restarts','prefix_root_layers','prefix_sub_layers','prefix_improvements','prefix_tight_pruned')
    totals=dict.fromkeys(fields,0);seeds=[];improved=0
    for r in rows:
        v={k:int(r[k]) for k in fields};e=v['beam_expanded'];seed=int(r['seed_length']);length=int(r['length'])
        if min(v.values())<0 or v['expanded']!=v['seed_expanded']+e or v['beam_legal']!=sum(v[k] for k in ('beam_inverse','beam_duplicate','beam_bound','beam_enqueued','id_gate_pruned','prefix_tight_pruned')) or not 2*e<=v['beam_legal']<=4*e or v['beam_inverse']>e or v['beam_dropped']>v['beam_enqueued']:raise ValueError('beam accounting')
        if seed>=0:
            seeds.append(seed)
            if not 0<=length<=seed:raise ValueError('lost incumbent')
            improved+=length<seed
        if seed!=-1 or v['seed_expanded']:raise ValueError('pure beam seed')
        if v['id_gate_pruned']>v['id_gate_checks'] or v['id_gate_passes']>v['beam_passes']:raise ValueError('ID gate counters')
        if mode=='ranktie' and any(v[k] for k in ('id_gate_passes','id_gate_checks','id_gate_pruned')):raise ValueError('control ID gate stats')
        if mode!='beam' and (v['rank_evaluations']!=v['beam_enqueued'] or v['rank_truncations']>v['beam_layers'] or v['rank_higher_kept']>v['beam_enqueued']):raise ValueError('rank stats')
        if v['prefix_layers_total']!=v['prefix_root_layers']+v['prefix_sub_layers'] or v['prefix_switches']>v['prefix_layers_total'] or v['prefix_improvements']>v['beam_improvements']:raise ValueError('prefix stats')
        if mode=='prefixfixed' and (v['prefix_weight_updates'] or v['prefix_cut_updates'] or v['prefix_tight_pruned']):raise ValueError('fixed policy changed')
        if v['rank_higher_kept']:raise ValueError('ranktie changed h cutoff')
        for k in fields:totals[k]+=v[k]
    e=max(1,totals['beam_expanded']);mean=f'{statistics.mean(seeds):.3f}' if seeds else '-'
    print(f"| {mode} | {wins}/{ties}/{losses} | {both} | {len(seeds)} | {mean} | {improved} | {totals['beam_expanded']} | {totals['beam_legal']/e:.4f} | {(totals['beam_legal']-totals['beam_inverse'])/e:.4f} | {totals['beam_enqueued']/e:.4f} | {totals['beam_dropped']} | {totals['beam_passes']} | {totals['beam_layers']} | {totals['rank_evaluations']} | {totals['rank_truncations']} | {totals['rank_higher_kept']} | {totals['id_gate_passes']} | {totals['id_gate_checks']} | {totals['id_gate_pruned']} | {totals['prefix_layers_total']} | {totals['prefix_switches']} | {totals['prefix_weight_updates']} | {totals['prefix_cut_updates']} | {totals['prefix_target_updates']} | {totals['prefix_restarts']} | {totals['prefix_root_layers']} | {totals['prefix_sub_layers']} | {totals['prefix_improvements']} | {totals['prefix_tight_pruned']} |")
