#!/usr/bin/env python3
import csv,sys,re
from pathlib import Path
from score_quality import read_corpus,load_rows
from own_exact import path_states
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
base=load_rows(root,'warm2',cases)
for mode in ('rankv2','seed150','seed500'):
    paired=load_rows(root,mode,cases)
    w=t=l=0;seeded=improved=0;seed_time=0;beam=astar=enqueued=legal=0
    for f in root.glob('*.csv'):
        if not re.fullmatch(mode+r'_\d+\.csv',f.name):continue
        for r in csv.DictReader(f.open()):
            i=int(r['case']);a=base[i];b=paired[i]
            x=a['length'] if a['found'] else float('inf');y=b['length'] if b['found'] else float('inf')
            w+=y<x;t+=y==x;l+=y>x
            s=int(r['seed_length']);p=r['seed_path'];sec=float(r['seed_seconds']);e=int(r['beam_expanded']);ae=int(r['astar_expanded']);n=int(r['beam_legal']);q=int(r['beam_enqueued'])
            assert int(r['expanded'])==e+ae and n==sum(int(r[k]) for k in ('beam_inverse','beam_duplicate','beam_bound','beam_enqueued'))
            assert 2*e<=n<=4*e and int(r['rank_evaluations'])==q and int(r['rank_higher_kept'])==0
            if mode=='rankv2':assert s==-1 and not p and ae==0
            if s>=0:
                assert mode!='rankv2' and len(p)==s and b['found'] and y<=s
                list(path_states(tuple(map(int,r['board'].split())),p))
                seeded+=1;improved+=y<s
            else:assert not p
            seed_time+=sec;beam+=e;astar+=ae;enqueued+=q;legal+=n
    assert w+t+l==len(base)
    print(f'| {mode} | {w}/{t}/{l} | {seeded} | {improved} | {seed_time/len(base):.5f} | {beam} | {astar} | {legal/max(beam,1):.4f} | {enqueued/max(beam,1):.4f} |')
