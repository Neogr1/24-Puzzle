"""Replay every result, compare paired paths, and print exact/upper-bound metrics."""
from pathlib import Path
import sys,csv,statistics,math
from bench import replay
def read(p):return list(csv.DictReader(open(p)))
def analyze(folder):
    for w in (4,6,7):
        boards={int(r['case']):list(map(int,r['board'].split())) for r in read(folder/f'input{w}.csv')}
        data={}
        for f in sorted(folder.glob(f'w{w}_*.csv'))+sorted(folder.glob(f'tabu{w}_*.csv')):
            for r in read(f):
                i,m=int(r['case']),int(r['arm']);assert (i,m)not in data and i in boards
                d=int(r['length'])
                if d>=0:
                    replay(boards[i],r['path'],w);assert d==len(r['path']) and d>=int(r['lower'])
                else:assert not r['path']
                data[i,m]=r
        arms=sorted({m for i,m in data})
        assert set(data)=={(i,m)for i in boards for m in arms}
        con={int(r['case']):r for r in read(folder/f'constructive{w}.csv')}
        assert set(con)==set(boards)
        for i,r in con.items():replay(boards[i],r['path'],w);assert int(r['length'])==len(r['path'])
        ref={i:min([int(con[i]['length'])]+[int(data[i,m]['length'])for m in arms if int(data[i,m]['length'])>=0])for i in boards}
        if w==4:
            exact={int(r['case']):r for r in read(folder/'exact15.csv')}
            assert set(exact)==set(boards)
            for i,r in exact.items():replay(boards[i],r['path'],w);assert int(r['optimal'])==len(r['path']) and int(r['optimal'])<=ref[i]
            ref={i:int(r['optimal'])for i,r in exact.items()}
        print(f'\n{w}×{w}: {len(boards)} states; reference mean={statistics.mean(ref.values()):.2f}; lower mean={statistics.mean(int(data[i,0]["lower"])for i in boards):.2f}')
        print('constructive mean=%.2f; sec=%.4f'%(statistics.mean(int(r['length'])for r in con.values()),statistics.mean(float(r['seconds'])for r in con.values())))
        if w==4:print('exact seconds=%.4f; max=%.4f'%(statistics.mean(float(r['seconds'])for r in exact.values()),max(float(r['seconds'])for r in exact.values())))
        base={i:min([int(con[i]['length'])]+[int(data[i,0]['length'])] if int(data[i,0]['length'])>=0 else [int(con[i]['length'])])for i in boards}
        for m in arms:
            rs=[data[i,m]for i in boards]
            ls={i:int(data[i,m]['length'])for i in boards}
            s=[v for v in ls.values()if v>=0]
            robust={i:min(int(con[i]['length']),v)if v>=0 else int(con[i]['length'])for i,v in ls.items()}
            print(f'{m}: solved={len(s)}/{len(boards)}; solved_mean={statistics.mean(s):.2f}; reference_match={sum(v==ref[i] for i,v in ls.items())}; mean_gap_solved={statistics.mean((v/ref[i]-1)*100 for i,v in ls.items()if v>=0):.2f}%; fallback_mean={statistics.mean(robust.values()):.2f}; fallback_WTL_vs0={sum(robust[i]<base[i]for i in boards)}/{sum(robust[i]==base[i]for i in boards)}/{sum(robust[i]>base[i]for i in boards)}; wall={statistics.mean(float(r["seconds"])for r in rs):.4f}; peak_process_RSS={max(int(r["rss_kib"])for r in rs)/1024:.2f} MiB; expanded={statistics.mean(int(r["expanded"])for r in rs):.0f}')
        print('fallback is a post-hoc combination and not an end-to-end 5s measurement.')
if __name__=='__main__':analyze(Path(sys.argv[1]))
