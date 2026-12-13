import csv,json,sys
from pathlib import Path
from score_quality import read_corpus,load_rows
root=Path(sys.argv[1]);cases,_=read_corpus(sys.argv[2])
modes=('mix3wide','vectorwide','cohortwide','vectorcohort')
rows={m:load_rows(root,m,cases) for m in modes}
out={}
def q(r):return r['length'] if r['found'] else float('inf')
for m in modes:
    raw=[r for f in root.glob(m+'_*.csv') for r in csv.DictReader(f.open())]
    assert len(raw)==len(cases)
    fields=('beam_expanded','beam_legal','beam_inverse','beam_duplicate','beam_bound','beam_enqueued','beam_dropped','beam_passes','beam_layers','beam_improvements','core_passes','diverse_passes','vector_evaluations','vector_swaps','archive_saved','archive_resumes','archive_improvements','archive_seed_count')
    sums={k:sum(int(r[k]) for r in raw) for k in fields}
    for r in raw:
        assert int(r['archive_resumes'])<=int(r['archive_seed_count'])<=64*int(r['archive_resumes'])
        assert int(r['beam_legal'])==sum(int(r[k]) for k in ('beam_inverse','beam_duplicate','beam_bound','beam_enqueued'))
        assert int(r['core_passes'])-int(r['diverse_passes']) in (0,1)
    out[m]={'totals':sums,'enqueued_per_exp':sums['beam_enqueued']/max(1,sums['beam_expanded']),
        'wtl':[sum(q(rows[m][i])<q(rows['mix3wide'][i]) for i in cases),sum(q(rows[m][i])==q(rows['mix3wide'][i]) for i in cases),sum(q(rows[m][i])>q(rows['mix3wide'][i]) for i in cases)]}
print(json.dumps(out,indent=2))
