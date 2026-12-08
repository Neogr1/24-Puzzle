"""Forward workspace branching counters; historical unprofiled rows stay missing."""
FIELDS=('expanded','legal','inverse','duplicate','bound','fresh','better')
def parse(row):
    if row.get('branch_profile','0')=='0':return None
    if row['branch_profile']!='1':raise ValueError('invalid branch profile')
    out={}
    for phase in ('pre','post'):
        a={k:int(row[f'branch_{phase}_{k}']) for k in FIELDS}
        if min(a.values())<0 or not 2*a['expanded']<=a['legal']<=4*a['expanded'] or a['inverse']>a['expanded'] or a['legal']!=sum(a[k] for k in FIELDS[2:]):
            raise ValueError('branch accounting mismatch')
        if phase=='pre' and a['bound']:raise ValueError('pruned before incumbent')
        out[phase]=a
    if sum(a['expanded'] for a in out.values())>int(row['expanded']):raise ValueError('branch expansions exceed total')
    return out

def aggregate(profiles):
    profiles=list(profiles)
    if not profiles or all(x is None for x in profiles):return None
    if any(x is None for x in profiles):raise ValueError('mixed profiled/unprofiled rows')
    out={}
    for phase in ('pre','post','all'):
        s={k:sum(a[p][k] for a in profiles for p in ('pre','post') if phase in (p,'all')) for k in FIELDS}
        n=s['expanded'];c=s['legal']-s['inverse'];add=s['fresh']+s['better']
        out[phase]={**s,'generated':c,'enqueued':add,'legal_per_expanded':s['legal']/n if n else None,'generated_per_expanded':c/n if n else None,'enqueued_per_expanded':add/n if n else None,'duplicate_pct':100*s['duplicate']/c if c else None,'bound_pct':100*s['bound']/c if c else None,'better_per_expanded':s['better']/n if n else None}
    return out

def table(modes):
    lines=['| Mode | Phase | Expansions | Legal / exp | Nonreverse / exp | Enqueued / exp | Duplicate % | Bound prune % |','| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |']
    for mode,data in modes.items():
        if data is None:continue
        for phase,a in data.items():
            def f(k):return '-' if a[k] is None else f'{a[k]:.4f}'
            lines.append(f"| {mode} | {phase} | {a['expanded']} | {f('legal_per_expanded')} | {f('generated_per_expanded')} | {f('enqueued_per_expanded')} | {f('duplicate_pct')} | {f('bound_pct')} |")
    return '\n'.join(lines)
