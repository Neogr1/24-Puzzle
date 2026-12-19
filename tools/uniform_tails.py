from audit_uniform import *
folder=Path(sys.argv[1])
with open(folder/'bounds.csv') as f:
    bounds={int(r['id']):(int(r['lower']),int(r['upper'])) for r in csv.DictReader(f)}
old=[int(l.split()[1]) for l in (repo/'benchmarks/deepcubea496.txt').read_text().splitlines() if l.strip() and not l.startswith('#')]
assert len(old)==496 and len(bounds)==4096
print('\n| 최소 거리 | 기존 496개 | 새 표본 하한 기준 | 새 표본 상한 기준 | 새 표본 비율 범위 |')
print('|---:|---:|---:|---:|---:|')
with open(folder/'tails.csv','w') as f:
    w=csv.writer(f,lineterminator='\n');w.writerow(['threshold','legacy496','uniform4096_min','uniform4096_max'])
    for t in range(0,2+max(u for l,u in bounds.values())):
        a=sum(d>=t for d in old);b=sum(l>=t for l,u in bounds.values());c=sum(u>=t for l,u in bounds.values())
        w.writerow([t,a,b,c])
        if t in (80,85,90,95,100,105,110,115,120):
            print(f'| {t} | {a} ({a/4.96:.2f}%) | {b} | {c} | {b/40.96:.2f}~{c/40.96:.2f}% |')
