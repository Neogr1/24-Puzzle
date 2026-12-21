"""Make an offline replay input. Pass extracted Actions artifact directories."""
import argparse,csv,itertools,pathlib,statistics,math
parser=argparse.ArgumentParser()
parser.add_argument('full',type=pathlib.Path,help='run 49288509047 results directory')
parser.add_argument('pilot',type=pathlib.Path,help='run 49784774739 results directory')
args=parser.parse_args()
def read(folder,count):
    rows=[r for f in sorted(folder.glob('rev8_*.csv')) for r in csv.DictReader(f.open())]
    assert len(rows)==len({r['board'] for r in rows})==count
    assert all(len(r['path'])==int(r['length']) for r in rows)
    return sorted(rows,key=lambda r:int(r['case']))
def failed(r):return int(r['length'])>int(r['known_optimal'])
def feature(r,k):
    if k=='G':return int(r['beam_seed'])-max(int(r['forward_lower']),int(r['inverse_lower']))
    return int(r[k])
def matched(rows,k):
    # Exact-stratum concordance for failure vs success, ties score half.
    pairs=[(feature(a,'G'),feature(b,'G')) for a in rows if failed(a) for b in rows
           if not failed(b) and feature(a,k)==feature(b,k)]
    return len(pairs),sum((a>b)+0.5*(a==b) for a,b in pairs)/len(pairs)
def save(file,pairs):
    with open(file,'w') as f:
        for tag,row in pairs:print(tag+row['case'],row['length'],row['board'],file=f)
datasets={'D':read(args.full/'deepcubea496_30s',496),'K':read(args.pilot/'korf50_30s',50),'U':read(args.pilot/'own_uniform100_30s',100)}
for tag in ('D','K'):
    rows=datasets[tag]
    for k in ('known_optimal','beam_seed'):
        print(tag,k,matched(rows,k))
    for a,b in [(0,20),(20,24),(24,200)]:
        sub=[r for r in rows if a<=feature(r,'G')<b]
        print(tag,a,len(sub),sum(map(failed,sub)))
save('miss.in',[(k,r) for k in ('D','K') for r in datasets[k] if failed(r)])
save('own.in',[('U',r) for r in datasets['U']])
save('all.in',[(k,r) for k in datasets for r in datasets[k]])
save('public.in',[('D',r) for r in datasets['D']])
